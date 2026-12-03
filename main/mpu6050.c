#include <stdint.h>
#include <stdbool.h>

#include "driver/i2c_master.h"
#include "esp_check.h"
#include "esp_log.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

#define SDA_PIN GPIO_NUM_21
#define SCL_PIN GPIO_NUM_22

#define REG_WHO_AM_I     0x75
#define REG_PWR_MGMT_1   0x6B
#define REG_GYRO_CONFIG  0x1B
#define REG_ACCEL_CONFIG 0x1C
#define REG_ACCEL_XOUT_H 0x3B

static const char *TAG = "MPU6050";

static int16_t signed_value(uint8_t high, uint8_t low)
{
    return (int16_t)(((uint16_t)high << 8) | low);
}

static esp_err_t read_registers(i2c_master_dev_handle_t sensor,
                                uint8_t reg, uint8_t *data, size_t count)
{
    return i2c_master_transmit_receive(sensor, &reg, 1, data, count, 1000);
}

static esp_err_t write_register(i2c_master_dev_handle_t sensor,
                                uint8_t reg, uint8_t value)
{
    uint8_t data[2] = {reg, value};
    return i2c_master_transmit(sensor, data, sizeof(data), 1000);
}

void app_main(void)
{
    i2c_master_bus_config_t bus_config = {
        .clk_source = I2C_CLK_SRC_DEFAULT,
        .i2c_port = I2C_NUM_0,
        .sda_io_num = SDA_PIN,
        .scl_io_num = SCL_PIN,
        .glitch_ignore_cnt = 7,
        .flags.enable_internal_pullup = true,
    };

    i2c_master_bus_handle_t bus;
    ESP_ERROR_CHECK(i2c_new_master_bus(&bus_config, &bus));

    // AD0 low gives address 0x68; AD0 high gives 0x69.
    uint8_t address = 0x68;
    if (i2c_master_probe(bus, address, 1000) != ESP_OK) {
        address = 0x69;
        if (i2c_master_probe(bus, address, 1000) != ESP_OK) {
            ESP_LOGE(TAG, "No MPU6050 at 0x68 or 0x69. Check wiring and power.");
            return;
        }
    }

    i2c_device_config_t sensor_config = {
        .dev_addr_length = I2C_ADDR_BIT_LEN_7,
        .device_address = address,
        .scl_speed_hz = 100000,
    };

    i2c_master_dev_handle_t sensor;
    ESP_ERROR_CHECK(i2c_master_bus_add_device(bus, &sensor_config, &sensor));

    uint8_t who_am_i;
    ESP_ERROR_CHECK(read_registers(sensor, REG_WHO_AM_I, &who_am_i, 1));
    ESP_LOGI(TAG, "Address: 0x%02X, WHO_AM_I: 0x%02X",
             address, who_am_i);

    if (who_am_i != 0x68) {
        ESP_LOGE(TAG, "Unexpected device ID; expected 0x68.");
        return;
    }

    ESP_ERROR_CHECK(write_register(sensor, REG_PWR_MGMT_1, 0x00));
    ESP_ERROR_CHECK(write_register(sensor, REG_ACCEL_CONFIG, 0x00)); // ±2 g
    ESP_ERROR_CHECK(write_register(sensor, REG_GYRO_CONFIG, 0x00));  // ±250 °/s
    vTaskDelay(pdMS_TO_TICKS(100));

    while (true) {
        uint8_t data[14];
        esp_err_t err = read_registers(sensor, REG_ACCEL_XOUT_H,
                                       data, sizeof(data));
        if (err != ESP_OK) {
            ESP_LOGE(TAG, "Sensor read failed: %s", esp_err_to_name(err));
            vTaskDelay(pdMS_TO_TICKS(1000));
            continue;
        }

        float ax = signed_value(data[0],  data[1])  / 16384.0f;
        float ay = signed_value(data[2],  data[3])  / 16384.0f;
        float az = signed_value(data[4],  data[5])  / 16384.0f;
        float temp = signed_value(data[6], data[7]) / 340.0f + 36.53f;
        float gx = signed_value(data[8],  data[9])  / 131.0f;
        float gy = signed_value(data[10], data[11]) / 131.0f;
        float gz = signed_value(data[12], data[13]) / 131.0f;

        ESP_LOGI(TAG, "Accel (g): X=%.2f Y=%.2f Z=%.2f | "
                 "Gyro (deg/s): X=%.2f Y=%.2f Z=%.2f | Temp=%.1f C",
                 ax, ay, az, gx, gy, gz, temp);

        vTaskDelay(pdMS_TO_TICKS(1000));
    }
}
