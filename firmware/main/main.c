#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "driver/i2c_master.h"
#include "esp_log.h"
#include "esp_timer.h"
#include <stdio.h>
#include "mpu6050.h"
#include "gps.h"

#define I2C_SDA_PIN 21
#define I2C_SCL_PIN 22
#define SAMPLE_PERIOD_MS 10   // 100 samples per second

static const char *TAG = "main";

void app_main(void)
{
    i2c_master_bus_config_t bus_config = {
        .i2c_port = I2C_NUM_0,
        .sda_io_num = I2C_SDA_PIN,
        .scl_io_num = I2C_SCL_PIN,
        .clk_source = I2C_CLK_SRC_DEFAULT,
        .glitch_ignore_cnt = 7,
        .flags.enable_internal_pullup = true,
    };
    i2c_master_bus_handle_t bus;
    ESP_ERROR_CHECK(i2c_new_master_bus(&bus_config, &bus));

    ESP_ERROR_CHECK(mpu6050_init(bus));
    ESP_ERROR_CHECK(gps_init());

    mpu6050_accel_t accel;
    gps_data_t gps = {0};

    // CSV header, printed once. Every line after this is one sample.
    printf("time_ms,ax,ay,az,lat,lon,fix\n");

    TickType_t last_wake = xTaskGetTickCount();
    while (1) {
        // Update the GPS values when a new line has arrived (about once a second)
        gps_read(&gps);

        if (mpu6050_read_accel(&accel) == ESP_OK) {
            long long time_ms = esp_timer_get_time() / 1000;
            printf("%lld,%.3f,%.3f,%.3f,%.6f,%.6f,%d\n",
                   time_ms, accel.x, accel.y, accel.z,
                   gps.latitude, gps.longitude, gps.has_fix);
        } else {
            ESP_LOGW(TAG, "Failed to read acceleration");
        }

        // Wait until the next 10 ms slot, so the timing stays even
        vTaskDelayUntil(&last_wake, pdMS_TO_TICKS(SAMPLE_PERIOD_MS));
    }
}
