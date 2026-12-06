#pragma once

#include <atomic>

// Only the capture task touches accelerometer SPI during a fast run. The main
// loop retains ownership of the SD file, air sensor, status LED and transports.
namespace fastMotion {
struct Sample {
    uint32_t elapsed;
    uint8_t axes[6];
};
QueueHandle_t queue;
SemaphoreHandle_t finished;
TaskHandle_t task;
std::atomic<bool> running{false}, overrun{false};
bool armed = false;
uint32_t origin, limitMs;
TickType_t period;

void capture(void *) {
    for (;;) {
        ulTaskNotifyTake(pdTRUE, portMAX_DELAY);
        TickType_t due = xTaskGetTickCount();
        while (running.load()) {
            Sample sample;
            sample.elapsed = millis() - origin;
            if (limitMs && sample.elapsed >= limitMs) break;
            if (xTaskGetTickCount()-due >= period) { overrun.store(true); break; }
            exchange(firstAxis | 0x80, sample.axes, sizeof(sample.axes), true);
            if (xQueueSend(queue, &sample, 0) != pdTRUE) { overrun.store(true); break; }
            vTaskDelayUntil(&due, period);
        }
        xSemaphoreGive(finished);
    }
}

bool prepare(Print &reply) {
    if (!queue) queue=xQueueCreate(1024,sizeof(Sample));
    if (!finished) finished=xSemaphoreCreateBinary();
    if (!queue || !finished || (!task && xTaskCreatePinnedToCore(capture,"motion",4096,nullptr,
            uxTaskPriorityGet(nullptr)+2,&task,xPortGetCoreID())!=pdPASS)) {
        reply.println("ERR Insufficient memory for high-rate capture."); return false;
    }
    ready=false; // Reconfigure the normal preview after capture.
    readRegister(identity);
    if (readRegister(identity)!=0x46) {
        reply.println("ERR Accelerometer unavailable for high-rate capture."); return false;
    }
    writeRegister(control,0);
    delay(5);
    // Same 800 Hz sensor ODR and ODR/9 filter for comparable shaker runs.
    writeRegister(outputRate,0x0A);
    writeRegister(control,activeHighResolution8g);
    delay(100);
    if (readRegister(outputRate)!=0x0A || readRegister(control)!=activeHighResolution8g) {
        reply.println("ERR Accelerometer configuration failed."); return false;
    }
    return true;
}

void start(uint32_t started, uint32_t duration, uint32_t interval) {
    static_assert(configTICK_RATE_HZ==1000,"High-rate motion requires millisecond ticks");
    origin=started;
    limitMs=duration;
    period=pdMS_TO_TICKS(interval);
    xQueueReset(queue);
    overrun.store(false);
    armed=true;
    running.store(true);
    xTaskNotifyGive(task);
}

void halt() {
    if (!armed) return;
    running.store(false);
    xSemaphoreTake(finished,portMAX_DELAY);
    armed=false;
}
}
