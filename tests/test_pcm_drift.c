// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
// Copyright (c) 2026 Lovelace Inc.
// Long Bluetooth playback with mismatched clocks, and what one trim does.
#include "pcm_drift.h"
#include "rtp_position.h"
#include <assert.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define CAP (32 * 1024)
#define PREFILL (CAP * 4 / 10)
#define BLOCK 353 // FRAME_SAMPLES + 1, as playback_task asks for

static uint8_t storage[CAP];

typedef struct { long underruns, drops; uint32_t trims, lo, hi; } result_t;

// Same priming rules as bt_a2dp_sink_read(); `burst` callbacks arrive at once.
static result_t play(double ppm, int callback, int burst, double hours) {
  pcm_fifo_t fifo;
  pcm_drift_t drift;
  static int16_t in[2048 * 2], out[BLOCK * 2];
  result_t r = {.lo = UINT32_MAX};
  pcm_fifo_init(&fifo, storage, CAP);
  pcm_drift_init(&drift, PREFILL / 4);
  double t_in = 0, t_out = 0;
  bool primed = false;
  while (t_out < hours * 3600) {
    if (t_in <= t_out) {
      for (int i = 0; i < burst; i++) {
        size_t bytes = (size_t)callback * 4;
        if (bytes <= fifo.capacity - fifo.used) pcm_fifo_write(&fifo, in, bytes);
        else r.drops++;
      }
      t_in += callback * burst / (44100.0 * (1 + ppm * 1e-6));
      continue;
    }
    if (!primed && fifo.used >= PREFILL) { primed = true; pcm_drift_reset(&drift, &fifo); }
    if (primed) {
      pcm_drift_read(&drift, &fifo, out, BLOCK);
      if (!fifo.used) { primed = false; r.underruns++; }
      if (t_out > 600) {
        if (fifo.used / 4 < r.lo) r.lo = fifo.used / 4;
        if (fifo.used / 4 > r.hi) r.hi = fifo.used / 4;
      }
    }
    t_out += BLOCK / 44100.0;
  }
  r.trims = drift.trims;
  return r;
}

static void test_long_playback(void) {
  const double ppm[] = {-200, -50, -20, 0, 20, 50, 200};
  for (size_t i = 0; i < sizeof(ppm) / sizeof(*ppm); i++) {
    for (int burst = 1; burst <= 3; burst++) {
      result_t r = play(ppm[i], 512, burst, 24);
      printf("  %+4.0f ppm burst %d: underruns %ld drops %ld trims %u fill %u..%u\n",
             ppm[i], burst, r.underruns, r.drops, r.trims, r.lo, r.hi);
      assert(r.underruns == 0 && r.drops == 0);
      double expected = fabs(ppm[i]) * 1e-6 * 44100 * 24 * 3600;
      assert(fabs(r.trims - expected) < 1500); // corrects drift, does not hunt
    }
  }
}

// Every output frame must be an input frame or the one interpolated frame.
static void test_trim(int direction) {
  pcm_fifo_t fifo;
  pcm_drift_t drift;
  int16_t in[1000 * 2], out[BLOCK * 2];
  for (int i = 0; i < 1000; i++) { in[i * 2] = (int16_t)(i * 10); in[i * 2 + 1] = (int16_t)(-i * 10); }
  for (int i = 101; i < 1000; i++) in[i * 2] -= 9; // quietest step: 100 -> 101
  pcm_fifo_init(&fifo, storage, 1000 * 4);
  pcm_fifo_write(&fifo, in, sizeof(in));
  pcm_drift_init(&drift, direction > 0 ? 100 : 5000);
  pcm_drift_reset(&drift, &fifo);
  drift.phase = 100000;
  assert(pcm_drift_read(&drift, &fifo, out, BLOCK) == BLOCK && drift.trims == 1);
  assert(fifo.used / 4 == 1000u - BLOCK - direction); // consumed one more / less
  if (direction > 0) {
    assert(!memcmp(out, in, 101 * 4));
    assert(!memcmp(out + 101 * 2, in + 102 * 2, (BLOCK - 101) * 4));
  } else {
    assert(!memcmp(out, in, 101 * 4));
    assert(out[202] == (in[200] + in[202]) / 2 && out[203] == (in[201] + in[203]) / 2);
    assert(!memcmp(out + 102 * 2, in + 101 * 2, (BLOCK - 102) * 4));
  }
}

static void test_rtp_position(void) {
  // Pause/resume compares against this; it used to stop counting at 10 min.
  for (int64_t minutes = 1; minutes < 48 * 60; minutes += 7) {
    int64_t us = minutes * 60000000LL;
    uint32_t resume = 0xFFFFF000u + (uint32_t)((uint64_t)minutes * 60 * 44100);
    assert(rtp_position_after(0xFFFFF000u, us, 44100) == resume);
  }
  assert(rtp_position_after(7, -5, 44100) == 7);
}

int main(void) {
  test_trim(1);
  test_trim(-1);
  test_rtp_position();
  test_long_playback();
  puts("PCM drift and RTP position tests passed");
}
