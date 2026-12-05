#pragma once

#include <mbedtls/base64.h>

// Called from the Arduino loop only.
namespace logger {
#ifdef MOULD_LOGGER_REVB
auto &card = SD_MMC;
#else
auto &card = SD;
#endif
File active;
uint32_t started, lastFlush;
unsigned id;
bool mounted;
String air, humidity, mould;
const char header[] = "elapsed_ms,x_g,y_g,z_g,total_g,mould_C,air_C,rh_pct\n";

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
    active.close();
    card.end();
    mounted = false;
    status(Serial);
    status(phone);
    telemetryLine("ERR Recording stopped: SD write failed.");
}

void row(const String &motion) {
    if (!active) return;
    String csv = String(millis()-started) + "," + motion + "," + mould + "," + air + "," + humidity + "\n";
    if (active.print(csv) != csv.length() || active.getWriteError()) { failedWrite(); return; }
    if (millis()-lastFlush >= 1000) { active.flush(); lastFlush = millis(); }
}

void command(const char *line, Print &reply) {
    if (!strcmp(line,"STATUS")) { status(reply); return; }
    if (!strcmp(line,"STOP")) { if (active) { active.flush(); active.close(); } status(reply); return; }
    if (!storage(&reply)) return;
    if (!strcmp(line,"START")) {
        if (!active) {
            do { ++id; } while (card.exists(path(id)));
            active = card.open(path(id), FILE_WRITE);
            if (!active || active.print(header) != strlen(header)) { failedWrite(); return; }
            active.flush();
            started = lastFlush = millis();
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
    if (Serial) usb.poll(Serial);
    else usb.reset();
    if (phone.peerCount()) ble.poll(phone);
    else ble.reset();
}
}
