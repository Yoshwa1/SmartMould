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

void status() {
    telemetry("REC %u %lu\n", active ? id : 0, active ? millis()-started : 0UL);
}

bool storage() {
    if (mounted) return true;
#ifdef MOULD_LOGGER_REVB
    const bool ready = card.setPins(15, 16, 17) && card.begin("/sdcard", true);
#else
    const bool ready = card.begin(sdSelect);
#endif
    mounted = ready && (card.exists("/runs") || card.mkdir("/runs"));
    if (!mounted) {
        card.end();
        telemetryLine("ERR Insert a FAT-formatted microSD card and retry.");
    }
    return mounted;
}

void failedWrite() {
    active.close();
    card.end();
    mounted = false;
    status();
    telemetryLine("ERR Recording stopped: SD write failed.");
}

void row(const String &motion) {
    if (!active) return;
    String csv = String(millis()-started) + "," + motion + "," + mould + "," + air + "," + humidity + "\n";
    if (active.print(csv) != csv.length() || active.getWriteError()) { failedWrite(); return; }
    if (millis()-lastFlush >= 1000) { active.flush(); lastFlush = millis(); }
}

void command(const char *line) {
    if (!strcmp(line,"STATUS")) { status(); return; }
    if (!strcmp(line,"STOP")) { if (active) { active.flush(); active.close(); } status(); return; }
    if (!storage()) return;
    if (!strcmp(line,"START")) {
        if (!active) {
            do { ++id; } while (card.exists(path(id)));
            active = card.open(path(id), FILE_WRITE);
            if (!active || active.print(header) != strlen(header)) { failedWrite(); return; }
            active.flush();
            started = lastFlush = millis();
        }
        status();
    } else if (!strcmp(line,"LIST")) {
        File dir = card.open("/runs");
        if (!dir) { telemetryLine("ERR Cannot open runs directory."); return; }
        telemetryLine("RUNS");
        for (File file=dir.openNextFile(); file; file=dir.openNextFile()) {
            unsigned number; int used=0;
            if (!file.isDirectory() && sscanf(file.name(),"R%u.csv%n",&number,&used)==1 &&
                used && !file.name()[used] && !(active && number==id))
                telemetry("RUN %u %lu\n",number,(unsigned long)file.size());
            file.close();
        }
        telemetryLine("ENDRUNS");
    } else {
        unsigned number, offset; char extra;
        if (sscanf(line,"GET %u %u%c",&number,&offset,&extra)!=2 || (active && number==id)) {
            telemetryLine("ERR Invalid request."); return;
        }
        File file = card.open(path(number), FILE_READ);
        uint8_t data[480], encoded[641];
        if (!file || offset>=file.size() || !file.seek(offset)) { telemetryLine("ERR Cannot read run."); return; }
        int count=file.read(data,sizeof(data));
        size_t length=0;
        if(count<=0 || mbedtls_base64_encode(encoded,sizeof(encoded),&length,data,count)!=0) {
            telemetryLine("ERR SD read failed."); return;
        }
        phone.printf("DATA %u %u %s\n",number,offset,reinterpret_cast<char*>(encoded));
    }
}

void poll() {
    static char line[48];
    static size_t used=0;
    static bool overflow=false;
    if (!phone.peerCount()) { used=0; overflow=false; return; }
    while (phone.available()) {
        int c=phone.read();
        if(c=='\n') {
            line[used]=0;
            if (!overflow && used) command(line);
            used=0; overflow=false;
        } else if (c!='\r' && c>=0) {
            if(used+1<sizeof(line)) line[used++]=char(c); else overflow=true;
        }
    }
}
}
