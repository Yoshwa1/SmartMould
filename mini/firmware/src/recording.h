#pragma once

#include <mbedtls/base64.h>
#include <Preferences.h>
#include <fcntl.h>
#include <sys/stat.h>
#include <unistd.h>

// Called from the Arduino loop only.
namespace logger {
auto &card = SD_MMC;
File active;
uint32_t started, lastFlush;
uint32_t sampleInterval = 200, durationMs = 0;
unsigned id;
bool mounted;
bool saveError;
uint32_t lastActivity;
String air, humidity, mould;
bool validMotionRate(unsigned rate) {
    return rate==1 || rate==5 || rate==10 || rate==20 || rate==250 || rate==500;
}

struct DeviceConfig {
    unsigned motionHz = 5, airHz = 1, timed = 0, seconds = 60;

    bool valid() const {
        return validMotionRate(motionHz) &&
               (airHz==1 || airHz==2 || airHz==5) && timed<=1 && seconds>=1 && seconds<=86400;
    }
};
DeviceConfig config;
Preferences preferences;
bool preferencesReady = false;

void loadConfig() {
    preferencesReady = preferences.begin("compact-logger", false);
    DeviceConfig stored;
    if (preferencesReady && preferences.getBytesLength("config1")==sizeof(stored) &&
        preferences.getBytes("config1",&stored,sizeof(stored))==sizeof(stored) && stored.valid())
        config=stored;
}

void configReply(Print &reply) {
    reply.printf("CFG %u %u %u %u\n",config.motionHz,config.airHz,config.timed,config.seconds);
}

const char header[] = "elapsed_ms,x_g,y_g,z_g,total_g,mould_C,air_C,rh_pct,sensor\n";

String path(unsigned number) { return "/runs/R" + String(number) + ".csv"; }

void status(Print &reply) {
    reply.printf("REC %u %lu\n", active ? id : 0, active ? millis()-started : 0UL);
}

bool storage(Print *reply = nullptr) {
    if (mounted) return true;
    const bool ready = card.setPins(15, 16, 17) && card.begin("/sdcard", true);
    mounted = ready && (card.exists("/runs") || card.mkdir("/runs"));
    if (!mounted) {
        card.end();
        const char *message = "ERR Internal storage unavailable. For a blank chip, use USB: INITIALIZE BLANK STORAGE.";
        if (reply) reply->println(message);
        else telemetryLine(message);
    }
    return mounted;
}

void failedWrite() {
    saveError = true;
    fastMotion::halt();
    active.close();
    card.end();
    mounted = false;
    status(Serial);
    status(phone);
    telemetryLine("ERR Recording stopped: SD write failed.");
}

void drainMotion(uint32_t through, unsigned budget) {
    static uint32_t lastPreview = 0;
    fastMotion::Sample sample;
    while (active && budget-- && xQueuePeek(fastMotion::queue,&sample,0)==pdTRUE && sample.elapsed<=through) {
        xQueueReceive(fastMotion::queue,&sample,0);
        const float x=axisG(sample.axes), y=axisG(sample.axes+2), z=axisG(sample.axes+4);
        const float total=sqrtf(x*x+y*y+z*z);
        char csv[88];
        const int length=snprintf(csv,sizeof(csv),"%lu,%.3f,%.3f,%.3f,%.3f,,,,motion\n",
                                  (unsigned long)sample.elapsed,x,y,z,total);
        if (length<=0 || size_t(length)>=sizeof(csv) ||
            active.write((const uint8_t*)csv,length)!=size_t(length) || active.getWriteError()) {
            failedWrite(); return;
        }
        if (sample.elapsed-lastPreview>=100) {
            telemetry("X=%+.3f  Y=%+.3f  Z=%+.3f  total=%.3f g\n",x,y,z,total);
            lastPreview=sample.elapsed;
        }
    }
    if (active && millis()-lastFlush>=1000) { active.flush(); lastFlush=millis(); }
}

void row(const String &motion, bool airSample = false) {
    if (!active) return;
    const uint32_t elapsed=millis()-started;
    if (durationMs && elapsed>=durationMs) return;
    if (fastMotion::armed) {
        drainMotion(elapsed,1024);
        if (!active) return;
    }
    String csv = String(elapsed) + "," + motion +
        (airSample ? ",," + air + "," + humidity + ",air\n" : ",,,,motion\n");
    if (active.print(csv) != csv.length() || active.getWriteError()) { failedWrite(); return; }
    if (millis()-lastFlush >= 1000) { active.flush(); lastFlush = millis(); }
}

bool finishRun() {
    lastActivity = millis();
    if (fastMotion::armed) {
        fastMotion::halt();
        drainMotion(UINT32_MAX, 1024);
        if (fastMotion::overrun.load())
            telemetryLine("ERR High-rate capture interrupted. Saved buffered samples.");
    }
    if (!active) return !saveError;

    const size_t expectedBytes = active.position();
    active.flush();
    const bool writeOK = !active.getWriteError();
    active.close();
    // Arduino File::flush/close return void. Confirm the FAT file length
    // and request a checked sync before permitting power removal.
    const String fullPath = String("/sdcard") + path(id);
    const int fd = open(fullPath.c_str(), O_RDWR);
    struct stat info = {};
    bool saved = writeOK && fd >= 0 && fsync(fd) == 0 && fstat(fd, &info) == 0 &&
                 info.st_size >= 0 && static_cast<size_t>(info.st_size) == expectedBytes;
    if (fd >= 0 && close(fd) != 0) saved = false;
    saveError = !saved;
    if (!saved) telemetryLine("ERR Run save could not be verified. Power stays on.");
    return saved;
}

void command(const char *line, Print &reply) {
    if (strcmp(line,"STATUS") && strcmp(line,"CONFIG")) lastActivity = millis();
    if (!strcmp(line,"STATUS")) {
        status(reply);
        reply.println("MODEL Mini");
        reply.println("CAP START_OPTIONS");
        reply.println("CAP FAST_MOTION");
        reply.println("CAP CONFIG1");
        return;
    }
    if (!strcmp(line,"CONFIG")) { configReply(reply); return; }
    if (!strncmp(line,"CONFIG ",7)) {
        DeviceConfig next;
        char extra;
        if (active || sscanf(line+7,"%u %u %u %u%c",&next.motionHz,&next.airHz,&next.timed,&next.seconds,&extra)!=4 ||
            !next.valid()) { reply.println("CFGERR Stop recording and check the selected settings."); return; }
        if (!preferencesReady || preferences.putBytes("config1",&next,sizeof(next))!=sizeof(next)) {
            reply.println("CFGERR Could not save settings to device storage."); return;
        }
        config=next;
        configReply(reply);
        return;
    }
    if (!strcmp(line,"STOP")) {
        finishRun();
        status(reply);
        return;
    }
    if (&reply == &Serial && !strcmp(line,"INITIALIZE BLANK STORAGE")) {
        if (active || mounted) { reply.println("ERR Storage is in use or already initialized."); return; }
        const bool ok = card.setPins(15,16,17) && card.begin("/sdcard", true, true);
        mounted = ok && (card.exists("/runs") || card.mkdir("/runs"));
        if (!mounted) card.end();
        reply.println(mounted ? "OK Storage initialized" : "ERR Initialization failed");
        return;
    }
    if (!storage(&reply)) return;
    if (&reply == &Serial && !strncmp(line,"DELETE ",7)) {
        unsigned number;
        char extra;
        if (active || sscanf(line+7,"%u%c",&number,&extra)!=1 || !number) {
            reply.println("ERR Stop recording and specify one completed run number.");
        } else {
            reply.println(card.remove(path(number)) ? "OK Run deleted" : "ERR Could not delete run");
        }
        return;
    }
    if (!strcmp(line,"START") || !strncmp(line,"START ",6)) {
        unsigned rate = 5, seconds = 0;
        rate=config.motionHz;
        seconds=config.timed ? config.seconds : 0;
        char extra;
        if (line[5]) {
            bool valid=sscanf(line+6,"%u %u%c",&rate,&seconds,&extra)==2 && seconds<=86400;
            valid=valid && validMotionRate(rate);
            if (!valid) { reply.println("ERR Unsupported recording rate or duration."); return; }
        }
        if (!active) {
            if (rate>=250 && !fastMotion::prepare(reply)) return;
            do { ++id; } while (card.exists(path(id)));
            active = card.open(path(id), FILE_WRITE);
            if (active && rate>=250) active.setBufferSize(8192);
            if (!active || active.print(header) != strlen(header)) { failedWrite(); return; }
            active.flush();
            saveError = false;
            started = lastFlush = millis();
            sampleInterval = 1000 / rate;
            durationMs = seconds * 1000UL;
            if (rate>=250) fastMotion::start(started,durationMs,sampleInterval);
        }
        status(reply);
    } else if (!strcmp(line,"LIST")) {
        File dir = card.open("/runs");
        if (!dir) { reply.println("ERR Cannot open runs directory."); return; }
        reply.println("RUNS");
        for (File file=dir.openNextFile(); file; file=dir.openNextFile()) {
            unsigned number; int used=0;
            if (!file.isDirectory() && sscanf(file.name(),"R%u.csv%n",&number,&used)==1 &&
                used && !file.name()[used] && !(active && number==id))
                reply.printf("RUN %u %lu\n",number,(unsigned long)file.size());
            file.close();
        }
        reply.println("ENDRUNS");
    } else {
        unsigned number, offset; char extra;
        if (sscanf(line,"GET %u %u%c",&number,&offset,&extra)!=2 || (active && number==id)) {
            reply.println("ERR Invalid request."); return;
        }
        File file = card.open(path(number), FILE_READ);
        uint8_t data[480], encoded[641];
        if (!file || offset>=file.size() || !file.seek(offset)) { reply.println("ERR Cannot read run."); return; }
        int count=file.read(data,sizeof(data));
        size_t length=0;
        if(count<=0 || mbedtls_base64_encode(encoded,sizeof(encoded),&length,data,count)!=0) {
            reply.println("ERR SD read failed."); return;
        }
        reply.printf("DATA %u %u %s\n",number,offset,reinterpret_cast<char*>(encoded));
    }
}

struct CommandReader {
    char line[48] = {};
    size_t used = 0;
    bool overflow = false;

    void reset() { used = 0; overflow = false; }

    void poll(Stream &port) {
        // Bound work per pass so neither transport can starve sensor sampling.
        for (unsigned n = 0; n < sizeof(line) && port.available(); ++n) {
            int c = port.read();
            if (c == '\n') {
                line[used] = 0;
                if (!overflow && used) command(line, port);
                reset();
            } else if (c != '\r' && c >= 0) {
                if (used + 1 < sizeof(line)) line[used++] = char(c);
                else overflow = true;
            }
        }
    }
};

void poll() {
    static CommandReader usb, ble;
    if (active && durationMs && millis()-started >= durationMs) {
        command("STOP", Serial);
        status(phone);
    }
    if (Serial) usb.poll(Serial);
    else usb.reset();
    if (phone.peerCount()) ble.poll(phone);
    else ble.reset();
}
}
