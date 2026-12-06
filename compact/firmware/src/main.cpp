#include <Arduino.h>
#include <BLE.h>
#ifdef MOULD_LOGGER_REVB
#include <SD_MMC.h>
#else
#include <SD.h>
#endif
#include <mbedtls/base64.h>
#include <cstdarg>
#include <SPI.h>
#include <Wire.h>
#include <Adafruit_SSD1306.h>
#include <math.h>

namespace {
BLEStream phone;

void telemetry(const char *format, ...) {
    char record[128];
    va_list args;
    va_start(args, format);
    const int length = vsnprintf(record, sizeof(record), format, args);
    va_end(args);
    if (length <= 0 || static_cast<size_t>(length) >= sizeof(record)) return;
    Serial.print(record);
    phone.write(reinterpret_cast<const uint8_t *>(record), length);
}

void telemetryLine(const char *message) {
    telemetry("%s\n", message);
}

#ifdef MOULD_LOGGER_REVB
constexpr uint8_t accelSelect = 10;
#else
constexpr uint8_t accelSelect = D10;
constexpr uint8_t sdSelect = D4;
#endif
constexpr uint8_t identity = 0x13;
constexpr uint8_t control = 0x1B;
constexpr uint8_t outputRate = 0x21;
constexpr uint8_t firstAxis = 0x08;
constexpr uint8_t activeHighResolution8g = 0xC0;
const SPISettings settings(1000000, MSBFIRST, SPI_MODE3);
bool ready = false;
constexpr uint8_t airAddress = 0x44;
constexpr uint8_t mouldAddress = 0x60;
constexpr uint8_t cavityAddress = 0x67;
constexpr uint8_t typeTConfig = 0x20;  // MCP9600 register 0x05, type bits 6:4.
#ifdef MOULD_LOGGER_REVB
constexpr uint8_t recordButton = 39;
#ifdef MOULD_LOGGER_COMPACT
Adafruit_SSD1306 oled(128, 32, &Wire, -1);
#else
Adafruit_SSD1306 oled(128, 64, &SPI, 47, 48, 21);  // J8 D/C, reset, chip select
#endif
#else
Adafruit_SSD1306 oled(128, 64, &Wire, -1);
#endif
bool oledReady = false;

void beginDisplay() {
#ifdef MOULD_LOGGER_REVB
#ifdef MOULD_LOGGER_COMPACT
    Wire.beginTransmission(0x3C);
    oledReady = Wire.endTransmission() == 0 && oled.begin(SSD1306_SWITCHCAPVCC, 0x3C, false, false);
#else
    oledReady = oled.begin(SSD1306_SWITCHCAPVCC, 0, true, false);
#endif
    if (oledReady) {
        oled.clearDisplay();
        oled.setTextColor(SSD1306_WHITE);
        oled.setTextWrap(false);
        oled.display();
    }
#else
    const uint8_t addresses[] = {0x3C, 0x3D};
    for (uint8_t address : addresses) {
        Wire.beginTransmission(address);
        if (Wire.endTransmission() != 0) continue;
        oledReady = oled.begin(SSD1306_SWITCHCAPVCC, address, false, false);
        if (!oledReady) break;
        oled.clearDisplay();
        oled.setTextColor(SSD1306_WHITE);
        oled.setTextWrap(false);
        oled.setCursor(0, 0);
        oled.print("Mould: waiting");
        oled.setCursor(0, 24);
        oled.print("Waiting for motion");
        oled.display();
        telemetry("OLED ready at 0x%02X\n", address);
        return;
    }
    telemetryLine("OLED unavailable");
#endif
}

void displayAcceleration(float x, float y, float z, float total) {
    if (!oledReady) return;
    oled.fillRect(0, 24, 128, 40, SSD1306_BLACK);
    oled.setTextSize(1);
    oled.setCursor(0, 24);
    // Each angle is the elevation of the positive sensor axis above horizontal.
    // Hide the estimate when the measured magnitude is far from gravity.
    if (fabsf(total - 1.0f) <= 0.15f) {
        const float xDeg = atan2f(x, hypotf(y, z)) * RAD_TO_DEG;
        const float yDeg = atan2f(y, hypotf(x, z)) * RAD_TO_DEG;
        const float zDeg = atan2f(z, hypotf(x, y)) * RAD_TO_DEG;
        oled.printf("X %+4.0f deg\nY %+4.0f deg\nZ %+4.0f deg\n", xDeg, yDeg, zDeg);
    } else {
        oled.print("X  -- deg\nY  -- deg\nZ  -- deg\n");
    }
    oled.printf("G  %.2f g", total);
    oled.display();
}

void displayMould(const char *reading) {
#ifndef MOULD_LOGGER_REVB
    if (!oledReady) return;
    oled.fillRect(0, 0, 128, 24, SSD1306_BLACK);
    oled.setCursor(0, 0);
    oled.setTextSize(1);
    oled.print("Mould temperature");
    oled.setCursor(0, 8);
    oled.setTextSize(2);
    oled.print(reading);
    oled.display();
#endif
}

bool validAirWord(const uint8_t *word) {
    uint8_t crc = 0xFF;
    for (size_t byte = 0; byte < 2; ++byte) {
        crc ^= word[byte];
        for (int bit = 0; bit < 8; ++bit) {
            crc = (crc & 0x80) ? (crc << 1) ^ 0x31 : crc << 1;
        }
    }
    return crc == word[2];
}

#ifdef MOULD_LOGGER_COMPACT
void exchange(uint8_t command, uint8_t *data, size_t count, bool reading);
uint8_t readRegister(uint8_t address);
void writeRegister(uint8_t address, uint8_t value);
float axisG(const uint8_t *bytes);
#endif
} // namespace
#ifdef MOULD_LOGGER_COMPACT
#include "fast_motion.h"
#endif
#include "recording.h"
namespace {
void reportAir() {
    logger::air = logger::humidity = "";
    Wire.beginTransmission(airAddress);
#ifdef MOULD_LOGGER_REVB
    Wire.write(0xFD);  // SHT45 high-precision single shot, heater off.
#else
    Wire.write(0x24);  // High repeatability, single shot, no clock stretching.
    Wire.write(0x00);
#endif
    if (Wire.endTransmission() != 0) {
        telemetryLine("AIR_ERROR=no_ack");
        return;
    }
#ifdef MOULD_LOGGER_REVB
    delay(10);  // SHT45 maximum conversion time is 8.3 ms.
#else
    delay(20);
#endif
    uint8_t data[6];
    if (Wire.requestFrom(airAddress, sizeof(data)) != sizeof(data)) {
        telemetryLine("AIR_ERROR=short_read");
        return;
    }
    for (uint8_t &value : data) value = Wire.read();
    if (!validAirWord(data) || !validAirWord(data + 3)) {
        telemetryLine("AIR_ERROR=crc");
        return;
    }
    const uint16_t rawTemp = (data[0] << 8) | data[1];
    const uint16_t rawRh = (data[3] << 8) | data[4];
    const float temperature = -45.0f + 175.0f * rawTemp / 65535.0f;
#ifdef MOULD_LOGGER_REVB
    const float humidity = constrain(-6.0f + 125.0f * rawRh / 65535.0f, 0.0f, 100.0f);
#else
    const float humidity = 100.0f * rawRh / 65535.0f;
#endif
    logger::air = String(temperature, 2);
    logger::humidity = String(humidity, 2);
    telemetry("AIR_C=%.2f RH_PCT=%.2f\n", temperature, humidity);
}

bool readI2CRegister(uint8_t address, uint8_t reg, uint8_t *out, size_t count) {
    Wire.beginTransmission(address);
    Wire.write(reg);
    if (Wire.endTransmission(false) != 0) return false;
    if (Wire.requestFrom(address, count) != count) return false;
    for (size_t i = 0; i < count; ++i) out[i] = Wire.read();
    return true;
}

void reportThermocouples() {
    static uint32_t previous = 0;
    const uint32_t now = millis();
    if (now - previous < 1000) return;
    previous = now;

    // The cavity probe is awaiting installation. Verify the converter only.
    uint8_t cavityId[2];
    if (!readI2CRegister(cavityAddress, 0x20, cavityId, sizeof(cavityId))) {
        telemetryLine("CAVITY_AMP=no_response");
    } else if (cavityId[0] == 0x40) {
        telemetryLine("CAVITY_AMP=present");
    } else {
        telemetryLine("CAVITY_AMP=wrong_id");
    }

    logger::mould = "";
    uint8_t config;
    if (!readI2CRegister(mouldAddress, 0x05, &config, 1)) {
        displayMould("No MCP9600");
        telemetryLine("MOULD_ERROR=no_response");
        return;
    }
    if (config != typeTConfig) {
        Wire.beginTransmission(mouldAddress);
        Wire.write(0x05);
        Wire.write(typeTConfig);
        const bool written = Wire.endTransmission() == 0;
        displayMould(written ? "Settling" : "No MCP9600");
        telemetryLine(written ? "MOULD_ERROR=settling" : "MOULD_ERROR=no_response");
        return;  // Verify configuration and read after the next conversion.
    }
    uint8_t status;
    uint8_t hot[2];
    if (!readI2CRegister(mouldAddress, 0x04, &status, 1) || !readI2CRegister(mouldAddress, 0x00, hot, 2)) {
        displayMould("No MCP9600");
        telemetryLine("MOULD_ERROR=no_response");
        return;
    }
    if (status & 0x10) {
        displayMould("Range err");
        telemetryLine("MOULD_ERROR=input_range");
        return;
    }
    const int16_t raw = static_cast<int16_t>((hot[0] << 8) | hot[1]);
    const float temperatureC = raw / 16.0f;
    logger::mould = String(temperatureC, 2);
    char reading[16];
    snprintf(reading, sizeof(reading), "%.1f C", temperatureC);
    displayMould(reading);
    telemetry("MOULD_C=%.2f\n", temperatureC);
}

void exchange(uint8_t command, uint8_t *data, size_t count, bool reading) {
    SPI.beginTransaction(settings);
    digitalWrite(accelSelect, LOW);
    SPI.transfer(command);
    for (size_t i = 0; i < count; ++i) {
        if (reading) data[i] = SPI.transfer(0);
        else SPI.transfer(data[i]);
    }
    digitalWrite(accelSelect, HIGH);
    SPI.endTransaction();
}

uint8_t readRegister(uint8_t address) {
    uint8_t value;
    exchange(address | 0x80, &value, 1, true);
    return value;
}

void writeRegister(uint8_t address, uint8_t value) {
    exchange(address, &value, 1, false);
}

float axisG(const uint8_t *bytes) {
    const int16_t raw = static_cast<int16_t>((bytes[1] << 8) | bytes[0]);
    return raw / 4096.0f;
}
}

#ifdef MOULD_LOGGER_REVB
void serviceFrontPanel() {
    static bool stable = HIGH, previous = HIGH;
    static uint32_t changed = 0, lastDisplay = 0, lastMount = 0;
    const uint32_t now = millis();
    const bool input = digitalRead(recordButton);
    if (input != previous) { previous = input; changed = now; }
    if (input != stable && now - changed >= 30) {
        stable = input;
        if (stable == LOW) {
            logger::command(logger::active ? "STOP" : "START", Serial);
            logger::status(phone);
        }
    }
    if (!oledReady || now - lastDisplay < 1000) return;
    lastDisplay = now;
    if (!logger::mounted && (lastMount == 0 || now - lastMount >= 5000)) {
        lastMount = now;
        logger::storage();
    }
    oled.clearDisplay();
    oled.setTextSize(1);
    oled.setCursor(0, 0);
    uint8_t soc[2];
    if (readI2CRegister(0x36, 0x04, soc, sizeof(soc))) {
        oled.printf("Battery  %u%%\n", unsigned(min(100, int(soc[0]))));
    } else oled.println("Battery  --");
    if (logger::mounted) {
        const uint64_t total = logger::card.totalBytes();
        const uint64_t used = logger::card.usedBytes();
        if (total && used <= total)
            oled.printf("Free     %lu MiB\n", (unsigned long)((total - used) >> 20));
        else oled.println("Free     --");
    } else oled.println("SD card  unavailable");
    oled.setCursor(0, oled.height() == 32 ? 16 : 24);
    oled.print(logger::active ? "RECORDING" : "Stopped");
#ifdef MOULD_LOGGER_COMPACT
    oled.setCursor(0, 24);
    oled.printf("Air %sC %s%%", logger::air.c_str(), logger::humidity.c_str());
#else
    oled.setCursor(0, 40);
    oled.printf("Air %s C\nRH  %s %%", logger::air.c_str(), logger::humidity.c_str());
#endif
    oled.display();
}
#endif

void setup() {
#ifdef MOULD_LOGGER_REVB
    pinMode(recordButton, INPUT_PULLUP);
    SPI.begin(12, 13, 11, accelSelect);
    Wire.begin(8, 9);
#else
    pinMode(sdSelect, OUTPUT);
    digitalWrite(sdSelect, HIGH);
    SPI.begin();
    Wire.begin();  // Nano ESP32 default SDA=A4, SCL=A5.
#endif
    pinMode(accelSelect, OUTPUT);
    digitalWrite(accelSelect, HIGH);
    Serial.begin(115200);
    delay(200);
#ifdef MOULD_LOGGER_COMPACT
    logger::loadConfig();
#endif
    beginDisplay();
    const BTStatus status = phone.begin("Smart Mould");
    if (!status) Serial.printf("Bluetooth startup failed: %s\n", status.toString());
}

void loop() {
    // Service BLE file requests between sensor updates, including on sensor retries.
    static uint32_t nextSample = 0;
    logger::poll();
#ifdef MOULD_LOGGER_REVB
    serviceFrontPanel();
#endif
    static uint32_t nextAir = 0;
    static unsigned previousRun = 0;
    const unsigned currentRun = logger::active ? logger::id : 0;
    if (previousRun != currentRun) {
        nextSample = nextAir = millis();
        previousRun = currentRun;
    }
    if (int32_t(millis()-nextAir)>=0) {
#ifdef MOULD_LOGGER_COMPACT
        nextAir=millis()+1000/(currentRun ? logger::config.airHz : 1);
        reportAir();
        logger::row(",,,",true);
#else
        nextAir=millis()+1000;
        reportAir();
#endif
    }
#ifdef MOULD_LOGGER_COMPACT
    if (fastMotion::armed) {
        logger::drainMotion(millis()-logger::started,128);
        if (fastMotion::armed && fastMotion::overrun.load()) logger::command("STOP",Serial);
        delay(1);
        return;
    }
#endif
    if (int32_t(millis() - nextSample) < 0) { delay(1); return; }
    nextSample = millis() + (logger::active ? logger::sampleInterval : 200);

#ifndef MOULD_LOGGER_COMPACT
    reportThermocouples();
#endif
    if (!ready) {
        readRegister(identity);  // Dummy transaction before first access on shared SPI.
        const uint8_t id = readRegister(identity);
        telemetry("WHO_AM_I = 0x%02X (expected 0x46)\n", id);
        if (id != 0x46) {
            logger::row(",,,");
            nextSample = millis() + 1000;
            return;
        }
        writeRegister(control, 0);  // Configure in standby.
        delay(5);
        writeRegister(outputRate, 0x06);  // 50 Hz for the tilt test.
        writeRegister(control, activeHighResolution8g);
        delay(100);
        ready = readRegister(control) == activeHighResolution8g && readRegister(outputRate) == 0x06;
        if (!ready) {
            telemetryLine("Configuration readback failed");
            logger::row(",,,");
            nextSample = millis() + 1000;
            return;
        }
    }
    uint8_t bytes[6];
    exchange(firstAxis | 0x80, bytes, sizeof(bytes), true);
    const float x = axisG(bytes), y = axisG(bytes + 2), z = axisG(bytes + 4);
    const float total = sqrtf(x*x + y*y + z*z);
    if (logger::active) logger::row(String(x,3)+","+String(y,3)+","+String(z,3)+","+String(total,3));
#ifndef MOULD_LOGGER_REVB
    displayAcceleration(x, y, z, total);
#endif
    telemetry("X=%+.3f  Y=%+.3f  Z=%+.3f  total=%.3f g\n",
                  x, y, z, total);

}
