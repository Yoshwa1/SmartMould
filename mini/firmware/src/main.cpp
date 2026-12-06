#include <Arduino.h>
#include <BLE.h>
#include <SD_MMC.h>
#include <mbedtls/base64.h>
#include <cstdarg>
#include <SPI.h>
#include <Wire.h>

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

constexpr uint8_t accelSelect = 10;
constexpr uint8_t identity = 0x13;
constexpr uint8_t control = 0x1B;
constexpr uint8_t outputRate = 0x21;
constexpr uint8_t firstAxis = 0x08;
constexpr uint8_t activeHighResolution8g = 0xC0;
const SPISettings settings(1000000, MSBFIRST, SPI_MODE3);
bool ready = false;
constexpr uint8_t airAddress = 0x44;
constexpr uint8_t recordButton = 39;  // LTC2954 debounced /INT
constexpr uint8_t powerKill = 4;      // External pull-up to switched 3V3
constexpr uint8_t statusLed = 21;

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

void exchange(uint8_t command, uint8_t *data, size_t count, bool reading);
uint8_t readRegister(uint8_t address);
void writeRegister(uint8_t address, uint8_t value);
float axisG(const uint8_t *bytes);
} // namespace
#include "fast_motion.h"
#include "recording.h"
namespace {
void reportAir() {
    logger::air = logger::humidity = "";
    Wire.beginTransmission(airAddress);
    Wire.write(0xFD);  // SHT45 high-precision single shot, heater off.
    if (Wire.endTransmission() != 0) {
        telemetryLine("AIR_ERROR=no_ack");
        return;
    }
    delay(10);  // SHT45 maximum conversion time is 8.3 ms.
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
    const float humidity = constrain(-6.0f + 125.0f * rawRh / 65535.0f, 0.0f, 100.0f);
    logger::air = String(temperature, 2);
    logger::humidity = String(humidity, 2);
    telemetry("AIR_C=%.2f RH_PCT=%.2f\n", temperature, humidity);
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

namespace {
constexpr uint32_t holdMs = 3000;
constexpr uint32_t idleMs = 10UL * 60 * 1000;
struct ButtonEdge { uint32_t at; bool down; };
QueueHandle_t buttonEdges;
bool pressed, shutdownAttempted;
uint32_t pressedAt;

void ARDUINO_ISR_ATTR buttonChanged() {
    const ButtonEdge edge = {millis(),
                             digitalRead(recordButton) == LOW};
    BaseType_t wake = pdFALSE;
    xQueueSendFromISR(buttonEdges, &edge, &wake);
    if (wake) portYIELD_FROM_ISR();
}

void powerDown() {
    if (!logger::finishRun()) return;
    if (logger::mounted) {
        logger::card.end();
        logger::mounted = false;
    }
    digitalWrite(statusLed, LOW);
    pinMode(powerKill, OUTPUT_OPEN_DRAIN);
    digitalWrite(powerKill, LOW);
    for (;;) delay(100);
}

void handleButton(ButtonEdge edge) {
    logger::lastActivity = millis();
    if (edge.down) {
        if (!pressed) {
            pressedAt = edge.at;
            pressed = true;
            shutdownAttempted = false;
        }
        return;
    }
    if (!pressed) return;
    pressed = false;
    if (shutdownAttempted) return;
    if (edge.at - pressedAt >= holdMs) {
        powerDown();
    } else {
        logger::command(logger::active ? "STOP" : "START", Serial);
        logger::status(phone);
    }
}
}

void serviceFrontPanel() {
    static uint32_t lastMount = 0;
    ButtonEdge edge;
    while (xQueueReceive(buttonEdges, &edge, 0) == pdTRUE) handleButton(edge);
    const uint32_t now = millis();
    if (pressed && !shutdownAttempted && now - pressedAt >= holdMs && digitalRead(recordButton) == LOW) {
        shutdownAttempted = true;
        powerDown();
    }
    if (!pressed && !logger::active && !logger::saveError && now - logger::lastActivity >= idleMs)
        powerDown();
    if (!logger::mounted && (lastMount == 0 || now - lastMount >= 5000)) {
        lastMount = now;
        logger::storage();
    }
    const unsigned phase = now % 2000;
    const bool pulse = phase < 80 || (!logger::mounted && phase >= 200 && phase < 280);
    digitalWrite(statusLed, logger::saveError ? (phase % 400 < 200) : (logger::active || pulse));
}

void setup() {
    pinMode(powerKill, INPUT);  // R36 acknowledges power before the MCU boots.
    pinMode(recordButton, INPUT_PULLUP);
    buttonEdges = xQueueCreate(16, sizeof(ButtonEdge));
    if (!buttonEdges) ESP.restart();
    attachInterrupt(digitalPinToInterrupt(recordButton), buttonChanged, CHANGE);
    logger::lastActivity = millis();
    SPI.begin(12, 13, 11, accelSelect);
    Wire.begin(8, 9);
    pinMode(accelSelect, OUTPUT);
    digitalWrite(accelSelect, HIGH);
    Serial.begin(115200);
    delay(200);
    logger::loadConfig();
    pinMode(statusLed, OUTPUT);
    const BTStatus status = phone.begin("Smart Mould");
    if (!status) Serial.printf("Bluetooth startup failed: %s\n", status.toString());
}

void loop() {
    // Service BLE file requests between sensor updates, including on sensor retries.
    static uint32_t nextSample = 0;
    logger::poll();
    serviceFrontPanel();
    static uint32_t nextAir = 0;
    static unsigned previousRun = 0;
    const unsigned currentRun = logger::active ? logger::id : 0;
    if (previousRun != currentRun) {
        nextSample = nextAir = millis();
        previousRun = currentRun;
    }
    if (int32_t(millis()-nextAir)>=0) {
        nextAir=millis()+1000/(currentRun ? logger::config.airHz : 1);
        reportAir();
        logger::row(",,,",true);
    }
    if (fastMotion::armed) {
        logger::drainMotion(millis()-logger::started,128);
        if (fastMotion::armed && fastMotion::overrun.load()) logger::command("STOP",Serial);
        delay(1);
        return;
    }
    if (int32_t(millis() - nextSample) < 0) { delay(1); return; }
    nextSample = millis() + (logger::active ? logger::sampleInterval : 200);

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
    telemetry("X=%+.3f  Y=%+.3f  Z=%+.3f  total=%.3f g\n",
                  x, y, z, total);

}
