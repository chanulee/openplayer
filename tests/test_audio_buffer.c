// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
// Copyright (c) 2026 Lovelace Inc.
// The AirPlay jitter buffer: slots never overflow, order and data survive.
#include <stdlib.h>
#include "freertos/FreeRTOS.h"
#include "freertos/semphr.h"
#define pdTRUE 1
#define portMUX_INITIALIZER_UNLOCKED 0
static int critical; // the spinlock must not be held twice or left held
#define portENTER_CRITICAL(l) ((void)(l), critical++)
#define portEXIT_CRITICAL(l) ((void)(l), critical--)
#define xSemaphoreTakeFromISR(s, w) xSemaphoreTake(s, 0)
#define heap_caps_free free
SemaphoreHandle_t xSemaphoreCreateCounting(unsigned max, unsigned initial);
#include "../firmware/main/audio/audio_buffer.c"
#include <assert.h>
#include <stdio.h>

static int tokens;
void *heap_caps_malloc(size_t n, unsigned caps) { (void)caps; return malloc(n); }
SemaphoreHandle_t xSemaphoreCreateCounting(unsigned max, unsigned initial) { (void)max; tokens = (int)initial; return &tokens; }
int xSemaphoreTake(SemaphoreHandle_t s, TickType_t t) { (void)s; (void)t; return tokens ? (tokens--, 1) : 0; }
int xSemaphoreGive(SemaphoreHandle_t s) { (void)s; assert(critical == 0); tokens++; return 1; }
void vSemaphoreDelete(SemaphoreHandle_t s) { (void)s; }

int main(void) {
  audio_buffer_t b;
  audio_stats_t stats = {0};
  static int16_t pcm[AAC_FRAMES_PER_PACKET * 12];
  assert(audio_buffer_init(&b) == ESP_OK);

  // A sender that announces 3 or 11 channels must not write past a slot
  assert(!audio_buffer_queue_decoded(&b, &stats, 1, pcm, 243, 3));
  assert(!audio_buffer_queue_decoded(&b, &stats, 1, pcm, 352, 11));
  assert(audio_buffer_get_frame_count(&b) == 0 && b.free_top == b.capacity);

  // Out of order in, in order out, with the samples of that frame
  const uint32_t order[] = {704, 0, 1056, 352};
  for (int i = 0; i < 4; i++) {
    for (int s = 0; s < 704; s++) pcm[s] = (int16_t)(order[i] + (uint32_t)s);
    assert(audio_buffer_queue_decoded(&b, &stats, order[i], pcm, 352, 2));
  }
  for (uint32_t t = 0; t < 4 * 352; t += 352) {
    void *item;
    size_t size;
    assert(audio_buffer_take(&b, &item, &size, 0));
    audio_frame_header_t *h = item;
    const int16_t *samples = (const int16_t *)(h + 1);
    assert(h->rtp_timestamp == t && size == sizeof(*h) + 1408);
    assert(samples[0] == (int16_t)t && samples[703] == (int16_t)(t + 703));
    audio_buffer_return(&b, item);
  }

  // Overfull: the oldest frames go, no slot is lost
  for (uint32_t i = 0; i < 1100; i++)
    assert(audio_buffer_queue_decoded(&b, &stats, i * 352, pcm, 352, 2));
  uint32_t oldest;
  assert(audio_buffer_get_frame_count(&b) == 1000 && tokens == 1000);
  assert(audio_buffer_oldest_timestamp(&b, &oldest) && oldest == 100 * 352);
  audio_buffer_flush(&b);
  assert(b.free_top == b.capacity && tokens == 0 && critical == 0);
  audio_buffer_deinit(&b);
  puts("AirPlay buffer tests passed");
}
