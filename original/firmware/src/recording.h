#pragma once

#include <mbedtls/base64.h>
#ifdef MOULD_LOGGER_REVB
#include <Preferences.h>
#endif

// Called from the Arduino loop only.
namespace logger {
#ifdef MOULD_LOGGER_REVB
auto &card = SD_MMC;
#else
auto &card = SD;
#endif
File active;
uint32_t started, lastFlush;
uint32_t sampleInterval = 200, durationMs = 0;
unsigned id;
bool mounted;
String air, humidity, mould;
#ifdef MOULD_LOGGER_REVB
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
#ifdef MOULD_LOGGER_COMPACT
    preferencesReady = preferences.begin("compact-logger", false);
#else
    preferencesReady = preferences.begin("original-logger", false);
#endif
    DeviceConfig stored;
    if (preferencesReady && preferences.getBytesLength("config1")==sizeof(stored) &&
        preferences.getBytes("config1",&stored,sizeof(stored))==sizeof(stored) && stored.valid())
        config=stored;
}

void configReply(Print &reply) {
    reply.printf("CFG %u %u %u %u\n",config.motionHz,config.airHz,config.timed,config.seconds);
}

const char header[] = "elapsed_ms,x_g,y_g,z_g,total_g,mould_C,air_C,rh_pct,sensor\n";
#else
const char header[] = "elapsed_ms,x_g,y_g,z_g,total_g,mould_C,air_C,rh_pct\n";

#endif

String path(unsigned number) { return "/runs/R" + String(number) + ".csv"; }

void status(Print &reply) {
    reply.printf("REC %u %lu\n", active ? id : 0, active ? millis()-started : 0UL);
}

bool storage(Print *reply = nullptr) {
    if (mounted) return true;
#ifdef MOULD_LOGGER_REVB
    const bool ready = card.setPins(15, 16, 17) && card.begin("/sdcard", true);
#else
    const bool ready = card.begin(sdSelect);
#endif
    mounted = ready && (card.exists("/runs") || card.mkdir("/runs"));
    if (!mounted) {
        card.end();
        const char *message = "ERR Insert a FAT-formatted microSD card and retry.";
        if (reply) reply->println(message);
        else telemetryLine(message);
    }
    return mounted;
}

void failedWrite() {
#ifdef MOULD_LOGGER_REVB
    fastMotion::halt();
#endif
    active.close();
    card.end();
    mounted = false;
    status(Serial);
    status(phone);
    telemetryLine("ERR Recording stopped: SD write failed.");
}

#ifdef MOULD_LOGGER_REVB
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
#endif

void row(const String &motion, bool airSample = false) {
    if (!active) return;
#ifdef MOULD_LOGGER_REVB
    const uint32_t elapsed=millis()-started;
    if (durationMs && elapsed>=durationMs) return;
    if (fastMotion::armed) {
        drainMotion(elapsed,1024);
        if (!active) return;
    }
    String csv = String(elapsed) + "," + motion +
        (airSample ? "," + mould + "," + air + "," + humidity + ",air\n" : ",,,,motion\n");
#else
    String csv = String(millis()-started) + "," + motion + "," + mould + "," + air + "," + humidity + "\n";
#endif
    if (active.print(csv) != csv.length() || active.getWriteError()) { failedWrite(); return; }
    if (millis()-lastFlush >= 1000) { active.flush(); lastFlush = millis(); }
}

void command(const char *line, Print &reply) {
    if (!strcmp(line,"STATUS")) {
        status(reply);
#ifdef MOULD_LOGGER_COMPACT
        reply.println("MODEL Compact");
#elif defined(MOULD_LOGGER_REVB)
        reply.println("MODEL Original");
#endif
        reply.println("CAP START_OPTIONS");
#ifdef MOULD_LOGGER_REVB
        reply.println("CAP FAST_MOTION");
        reply.println("CAP CONFIG1");
#endif
        return;
    }
#ifdef MOULD_LOGGER_REVB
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
#endif
    if (!strcmp(line,"STOP")) {
#ifdef MOULD_LOGGER_REVB
        if (fastMotion::armed) {
            fastMotion::halt();
            drainMotion(UINT32_MAX,1024);
            if (fastMotion::overrun.load()) {
                telemetryLine("ERR High-rate capture interrupted. The run ends at the last buffered sample.");
            }
        }
#endif
        if (active) { active.flush(); active.close(); }
        status(reply);
        return;
    }
    if (!storage(&reply)) return;
    if (!strcmp(line,"START") || !strncmp(line,"START ",6)) {
        unsigned rate = 5, seconds = 0;
#ifdef MOULD_LOGGER_REVB
        rate=config.motionHz;
        seconds=config.timed ? config.seconds : 0;
#endif
        char extra;
        if (line[5]) {
            bool valid=sscanf(line+6,"%u %u%c",&rate,&seconds,&extra)==2 && seconds<=86400;
#ifdef MOULD_LOGGER_REVB
            valid=valid && validMotionRate(rate);
#else
            valid=valid && (rate==1 || rate==5 || rate==10 || rate==20);
#endif
            if (!valid) { reply.println("ERR Unsupported recording rate or duration."); return; }
        }
        if (!active) {
#ifdef MOULD_LOGGER_REVB
            if (rate>=250 && !fastMotion::prepare(reply)) return;
#endif
            do { ++id; } while (card.exists(path(id)));
            active = card.open(path(id), FILE_WRITE);
#ifdef MOULD_LOGGER_REVB
            if (active && rate>=250) active.setBufferSize(8192);
#endif
            if (!active || active.print(header) != strlen(header)) { failedWrite(); return; }
            active.flush();
            started = lastFlush = millis();
            sampleInterval = 1000 / rate;
            durationMs = seconds * 1000UL;
#ifdef MOULD_LOGGER_REVB
            if (rate>=250) fastMotion::start(started,durationMs,sampleInterval);
#endif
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
