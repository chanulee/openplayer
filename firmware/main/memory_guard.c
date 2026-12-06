// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
// Copyright (c) 2026 Lovelace Inc.
#include "memory_guard.h"

#include "auto_update.h"
#include "esp_attr.h"
#include "esp_heap_caps.h"
#include "esp_log.h"
#include "esp_system.h"
#include "esp_timer.h"
#include "playback_control.h"
#include "web_server.h"

static const char *TAG = "mem_guard";

#define SAMPLE_US (60LL * 1000 * 1000)
// AirPlay needs an 8 KB stack for each new connection; well below that the
// speaker can no longer accept one.
#define LOW_LARGEST_BYTES (6 * 1024)
#define LOW_FREE_BYTES (8 * 1024)
#define LOW_PSRAM_LARGEST_BYTES (256 * 1024)
#define MEMORY_GUARD_LOW_MIN 10
#define IDLE_MIN 15

#define RESTART_MAGIC 0x4D454D47u // "MEMG"

// Survives esp_restart() (not a power cycle).
static RTC_NOINIT_ATTR uint32_t s_rtc_magic;
static RTC_NOINIT_ATTR uint32_t s_rtc_count;

static esp_timer_handle_t s_timer;
static uint32_t s_minutes;
static uint32_t s_low_minutes;
static uint32_t s_idle_minutes;
static uint32_t s_restarts; // memory restarts since power-on
static bool s_last_was_guard;

static void sample(void *arg) {
  (void)arg;
  const uint32_t caps = MALLOC_CAP_INTERNAL | MALLOC_CAP_8BIT;
  size_t free_int = heap_caps_get_free_size(caps);
  size_t largest_int = heap_caps_get_largest_free_block(caps);
  size_t largest_ps = heap_caps_get_largest_free_block(MALLOC_CAP_SPIRAM);
  s_minutes++;

  bool low = largest_int < LOW_LARGEST_BYTES || free_int < LOW_FREE_BYTES ||
             largest_ps < LOW_PSRAM_LARGEST_BYTES;
  s_low_minutes = low ? s_low_minutes + 1 : 0;
  s_idle_minutes = web_server_nowplaying_active() ? 0 : s_idle_minutes + 1;

  if (s_minutes % 60 == 0 || s_low_minutes == 1) {
    ESP_LOGI(TAG,
             "internal free %u largest %u min %u, psram largest %u, "
             "up %lu min%s",
             (unsigned)free_int, (unsigned)largest_int,
             (unsigned)heap_caps_get_minimum_free_size(caps),
             (unsigned)largest_ps, (unsigned long)s_minutes,
             low ? " (low)" : "");
  }

  if (s_low_minutes >= MEMORY_GUARD_LOW_MIN && s_idle_minutes >= IDLE_MIN &&
      !auto_update_busy()) {
    ESP_LOGW(TAG, "Memory stayed low while idle: restarting to recover");
    s_rtc_magic = RESTART_MAGIC;
    s_rtc_count = s_restarts + 1;
    esp_restart();
  }
}

void memory_guard_start(void) {
  if (s_timer) {
    return;
  }
  if (esp_reset_reason() == ESP_RST_SW && s_rtc_magic == RESTART_MAGIC) {
    s_last_was_guard = true;
    s_restarts = s_rtc_count;
    ESP_LOGW(TAG, "Last restart was a memory recovery (%lu since power-on)",
             (unsigned long)s_restarts);
  }
  s_rtc_magic = 0;
  const esp_timer_create_args_t args = {.callback = sample,
                                        .name = "mem_guard"};
  if (esp_timer_create(&args, &s_timer) == ESP_OK) {
    esp_timer_start_periodic(s_timer, SAMPLE_US);
  }
}

void memory_guard_status_json(cJSON *obj) {
  const uint32_t caps = MALLOC_CAP_INTERNAL | MALLOC_CAP_8BIT;
  cJSON_AddNumberToObject(obj, "dram_min",
                          heap_caps_get_minimum_free_size(caps));
  cJSON_AddNumberToObject(obj, "psram_free",
                          heap_caps_get_free_size(MALLOC_CAP_SPIRAM));
  cJSON_AddNumberToObject(obj, "psram_largest",
                          heap_caps_get_largest_free_block(MALLOC_CAP_SPIRAM));
  cJSON_AddBoolToObject(obj, "memory_restart", s_last_was_guard);
  cJSON_AddNumberToObject(obj, "memory_restarts", s_restarts);
}
