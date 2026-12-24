// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
// Copyright (c) 2026 Lovelace Inc.
// Drives the offset filter of the real ptp_clock.c.
#include "../firmware/main/network/ptp_clock.c"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>

static uint32_t ticks = 100;
TickType_t xTaskGetTickCount(void) { return ticks; }
int64_t esp_timer_get_time(void) { return (int64_t)ticks * 10000; }
void vTaskDelay(TickType_t t) { ticks += t; }
BaseType_t xTaskCreate(void (*fn)(void *), const char *n, uint32_t s, void *a, unsigned p, TaskHandle_t *o) {
  (void)fn; (void)n; (void)s; (void)a; (void)p; (void)o; return pdFAIL;
}

#define MS 1000000LL
static void feed(int64_t offset, int samples) { // 8 Hz with +-2 ms of jitter
  for (int i = 0; i < samples; i++) { update_offset(offset + (i % 5 - 2) * MS); ticks += 12; }
}
static bool near(int64_t want) { return llabs(ptp_clock_get_offset_ns() - want) < 5 * MS; }

int main(void) {
  const int64_t base = 1000 * MS;
  ptp_clock_clear();
  feed(base, 100);
  assert(ptp_clock_is_locked() && near(base));

  ptp_clock_clear(); // first SYNC 80 ms late: used to stay unlocked forever
  update_offset(base - 80 * MS);
  feed(base, 24);
  assert(ptp_clock_is_locked() && near(base));

  feed(base + 300 * MS, 24); // master steps forward: followed within 3 s
  assert(ptp_clock_is_locked() && near(base + 300 * MS));
  feed(base, 39); // smaller offsets may be congestion: not believed yet
  assert(ptp_clock_is_locked() && near(base + 300 * MS));
  feed(base, 20);
  assert(ptp_clock_is_locked() && near(base));

  for (int i = 0; i < 200; i++) { // isolated or scattered outliers never win
    feed(base, 1);
    update_offset(base - (60 + i % 7 * 70) * MS);
    update_offset(base + (60 + i % 3 * 90) * MS);
    ticks += 24;
    assert(ptp_clock_is_locked() && near(base));
  }
  puts("PTP filter tests passed");
}
