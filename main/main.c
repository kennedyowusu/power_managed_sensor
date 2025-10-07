#include <stdio.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "esp_system.h"
#include "esp_log.h"
#include "esp_sleep.h"
#include "driver/gpio.h"
#include "dht22.h"

static const char *TAG = "POWER_SENSOR";

// LED Pin
#define LED_PIN GPIO_NUM_2

// DHT22 GPIO Pin
#define DHT22_PIN GPIO_NUM_4

// Deep sleep duration (30 seconds for testing, change to 600 for 10 minutes)
#define SLEEP_DURATION_SEC 30

// RTC memory - survives deep sleep
RTC_DATA_ATTR int boot_count = 0;
RTC_DATA_ATTR float last_temperature = 0.0;
RTC_DATA_ATTR float last_humidity = 0.0;

/**
 * Initialize LED
 */
static void led_init(void) {
    gpio_config_t io_conf = {
        .pin_bit_mask = (1ULL << LED_PIN),
        .mode = GPIO_MODE_OUTPUT,
        .pull_up_en = GPIO_PULLUP_DISABLE,
        .pull_down_en = GPIO_PULLDOWN_DISABLE,
        .intr_type = GPIO_INTR_DISABLE,
    };
    gpio_config(&io_conf);
    gpio_set_level(LED_PIN, 0);
}

/**
 * Blink LED pattern to show we're awake
 */
static void led_blink(int times) {
    for (int i = 0; i < times; i++) {
        gpio_set_level(LED_PIN, 1);
        vTaskDelay(pdMS_TO_TICKS(100));
        gpio_set_level(LED_PIN, 0);
        vTaskDelay(pdMS_TO_TICKS(100));
    }
}

/**
 * Print wake-up reason
 */
static void print_wake_reason(void) {
    esp_sleep_wakeup_cause_t wake_reason = esp_sleep_get_wakeup_cause();

    switch (wake_reason) {
        case ESP_SLEEP_WAKEUP_TIMER:
            ESP_LOGI(TAG, "Wake-up cause: Timer");
            break;
        case ESP_SLEEP_WAKEUP_UNDEFINED:
        default:
            ESP_LOGI(TAG, "Wake-up cause: Power-on reset");
            break;
    }
}

/**
 * Read DHT22 sensor with retry logic
 */
static bool read_sensor(float *temp, float *hum) {
    dht22_config_t dht_cfg = {
        .gpio_num = DHT22_PIN
    };

    // Try up to 3 times with delays between attempts
    for (int attempt = 1; attempt <= 3; attempt++) {
        ESP_LOGI(TAG, "Reading DHT22 (attempt %d/3)...", attempt);

        esp_err_t ret = dht22_read(&dht_cfg, temp, hum);

        if (ret == ESP_OK) {
            ESP_LOGI(TAG, "✓ Success: Temperature: %.1f°C, Humidity: %.1f%%", *temp, *hum);
            return true;
        }

        ESP_LOGW(TAG, "✗ Read failed on attempt %d", attempt);

        // Wait before retrying (except on last attempt)
        if (attempt < 3) {
            vTaskDelay(pdMS_TO_TICKS(2000));  // 2 seconds between attempts
        }
    }

    ESP_LOGE(TAG, "Failed to read sensor after 3 attempts");
    return false;
}

/**
 * Display sensor data summary
 */
static void display_summary(void) {
    ESP_LOGI(TAG, "=== Boot Summary ===");
    ESP_LOGI(TAG, "Boot count: %d", boot_count);
    ESP_LOGI(TAG, "Current reading: %.1f°C, %.1f%%", last_temperature, last_humidity);
    ESP_LOGI(TAG, "==================");
}

/**
 * Enter deep sleep mode
 */
static void enter_deep_sleep(void) {
    ESP_LOGI(TAG, "Entering deep sleep for %d seconds...", SLEEP_DURATION_SEC);

    // Blink LED 3 times to show we're going to sleep
    led_blink(3);

    // Configure timer wake-up (in microseconds)
    esp_sleep_enable_timer_wakeup(SLEEP_DURATION_SEC * 1000000ULL);

    // Small delay to ensure log is printed
    vTaskDelay(pdMS_TO_TICKS(100));

    // Enter deep sleep - ESP32 will reset on wake
    esp_deep_sleep_start();
}

void app_main(void) {
    // Increment boot count (persists across deep sleep)
    boot_count++;

    ESP_LOGI(TAG, "=================================");
    ESP_LOGI(TAG, "Power-Managed Sensor - Boot #%d", boot_count);
    ESP_LOGI(TAG, "=================================");

    // Print why we woke up
    print_wake_reason();

    // Initialize LED
    led_init();

    // Blink LED 2 times to show we're awake
    led_blink(2);

     // Give DHT22 time to stabilize after power-on/wake
    ESP_LOGI(TAG, "Waiting for sensor to stabilize...");
    vTaskDelay(pdMS_TO_TICKS(2000));

    // Read sensor
    float temperature, humidity;
    if (read_sensor(&temperature, &humidity)) {
        // Store in RTC memory (survives deep sleep)
        last_temperature = temperature;
        last_humidity = humidity;

        // Display summary
        display_summary();
    } else {
        ESP_LOGI(TAG, "Sensor read failed, keeping last values");
        display_summary();
    }

    // Wait 2 seconds before sleeping (so you can see the output)
    vTaskDelay(pdMS_TO_TICKS(2000));

    // Enter deep sleep
    enter_deep_sleep();
}
