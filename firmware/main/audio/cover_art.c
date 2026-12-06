// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
// Copyright (c) 2026 Lovelace Inc.
#include "cover_art.h"

#include "esp_heap_caps.h"
#include "freertos/FreeRTOS.h"
#include "freertos/semphr.h"
#include <string.h>

// Two buffers: the Bluetooth callback fills `rx` while web requests copy
// from `pub`. Publishing swaps them, so neither side waits on the other for
// longer than a pointer swap or a memcpy.
static uint8_t *s_rx, *s_pub;
static size_t s_rx_len, s_pub_len;
static bool s_rx_bad;
static uint32_t s_version, s_counter;
static portMUX_TYPE s_mux = portMUX_INITIALIZER_UNLOCKED;
static SemaphoreHandle_t s_lock;

static void ensure_lock(void) {
  if (!s_lock) {
    SemaphoreHandle_t l = xSemaphoreCreateMutex();
    taskENTER_CRITICAL(&s_mux);
    if (!s_lock) {
      s_lock = l;
      l = NULL;
    }
    taskEXIT_CRITICAL(&s_mux);
    if (l) {
      vSemaphoreDelete(l);
    }
  }
}

static uint8_t *psram_buf(void) {
  return heap_caps_malloc(COVER_ART_MAX_BYTES,
                          MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT);
}

void cover_art_clear(void) {
  ensure_lock();
  xSemaphoreTake(s_lock, portMAX_DELAY);
  s_pub_len = 0;
  s_version = 0;
  s_rx_len = 0;
  xSemaphoreGive(s_lock);
}

void cover_art_begin(void) {
  ensure_lock();
  xSemaphoreTake(s_lock, portMAX_DELAY);
  if (!s_rx) {
    s_rx = psram_buf();
  }
  s_rx_len = 0;
  s_rx_bad = s_rx == NULL;
  xSemaphoreGive(s_lock);
}

bool cover_art_append(const uint8_t *data, size_t len) {
  ensure_lock();
  xSemaphoreTake(s_lock, portMAX_DELAY);
  bool ok = !s_rx_bad && s_rx && s_rx_len + len <= COVER_ART_MAX_BYTES;
  if (ok) {
    memcpy(s_rx + s_rx_len, data, len);
    s_rx_len += len;
  } else {
    s_rx_bad = true;
  }
  xSemaphoreGive(s_lock);
  return ok;
}

void cover_art_finish(bool ok) {
  ensure_lock();
  xSemaphoreTake(s_lock, portMAX_DELAY);
  // Only JPEG/PNG thumbnails are published (AVRCP sends JPEG).
  bool image = s_rx_len > 4 && ((s_rx[0] == 0xFF && s_rx[1] == 0xD8) ||
                                (s_rx[0] == 0x89 && s_rx[1] == 'P'));
  if (ok && !s_rx_bad && image) {
    uint8_t *t = s_pub;
    s_pub = s_rx;
    s_pub_len = s_rx_len;
    s_rx = t;
    if (++s_counter == 0) {
      s_counter = 1;
    }
    s_version = s_counter;
  }
  s_rx_len = 0;
  s_rx_bad = false;
  xSemaphoreGive(s_lock);
}

uint32_t cover_art_version(void) { return s_version; }

uint8_t *cover_art_copy(size_t *len, uint32_t *version) {
  ensure_lock();
  uint8_t *out = NULL;
  xSemaphoreTake(s_lock, portMAX_DELAY);
  if (s_version && s_pub && s_pub_len) {
    out = heap_caps_malloc(s_pub_len, MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT);
    if (out) {
      memcpy(out, s_pub, s_pub_len);
      *len = s_pub_len;
      if (version) {
        *version = s_version;
      }
    }
  }
  xSemaphoreGive(s_lock);
  return out;
}

void cover_art_release(void) {
  ensure_lock();
  xSemaphoreTake(s_lock, portMAX_DELAY);
  heap_caps_free(s_rx);
  heap_caps_free(s_pub);
  s_rx = s_pub = NULL;
  s_rx_len = s_pub_len = 0;
  s_version = 0;
  xSemaphoreGive(s_lock);
}
