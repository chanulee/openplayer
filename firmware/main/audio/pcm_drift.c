// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
// Copyright (c) 2026 Lovelace Inc.
#include "pcm_drift.h"

#include <stdlib.h>
#include <string.h>

// ~4 s at 8 ms per block: far slower than SBC/radio bursts, far faster than
// the minutes a crystal needs to move the fill.
#define FILL_SHIFT 9
// Start trimming this far from the target, stop once it is reached
#define ENGAGE_FRAMES 330 // ~7.5 ms at 44.1 kHz
// One frame per 2048 = 488 ppm, several times the worst crystal mismatch
#define TRIM_INTERVAL 2048

void pcm_drift_init(pcm_drift_t *d, uint32_t target_frames) {
  *d = (pcm_drift_t){.target = target_frames};
}

void pcm_drift_reset(pcm_drift_t *d, const pcm_fifo_t *fifo) {
  d->fill_q8 = (int64_t)(fifo->used / 4) * 256;
  d->phase = 0;
  d->direction = 0;
}

// Index i with the smallest step between frames i and i + 1
static size_t quietest_step(const int16_t *pcm, size_t frames) {
  size_t best = 0;
  int best_step = INT32_MAX;
  for (size_t i = 0; i + 1 < frames; i++) {
    const int16_t *f = pcm + i * 2;
    int step = abs(f[2] - f[0]) + abs(f[3] - f[1]);
    if (step < best_step) {
      best_step = step;
      best = i;
    }
  }
  return best;
}

size_t pcm_drift_read(pcm_drift_t *d, pcm_fifo_t *fifo, int16_t *pcm,
                      size_t frames) {
  int64_t used_q8 = (int64_t)(fifo->used / 4) * 256;
  d->fill_q8 += (used_q8 - d->fill_q8) / (1 << FILL_SHIFT);
  int64_t error = d->fill_q8 / 256 - (int64_t)d->target;
  if (error > ENGAGE_FRAMES) {
    d->direction = 1;
  } else if (error < -ENGAGE_FRAMES) {
    d->direction = -1;
  } else if ((d->direction > 0 && error <= 0) ||
             (d->direction < 0 && error >= 0)) {
    d->direction = 0;
  }

  d->phase += (uint32_t)frames;
  // Leave short blocks alone: the FIFO is about to underrun anyway
  bool trim = d->direction != 0 && d->phase >= TRIM_INTERVAL && frames >= 4 &&
              fifo->used / 4 > frames;
  if (!trim) {
    return pcm_fifo_read(fifo, pcm, frames * 4) / 4;
  }
  d->phase = 0;
  d->trims++;
  if (d->direction > 0) {
    // Drop frame at + 1, then top the block up with the next one
    pcm_fifo_read(fifo, pcm, frames * 4);
    size_t at = quietest_step(pcm, frames);
    memmove(pcm + (at + 1) * 2, pcm + (at + 2) * 2, (frames - at - 2) * 4);
    pcm_fifo_read(fifo, pcm + (frames - 1) * 2, 4);
  } else {
    // Add the midpoint of frames at and at + 1 between them
    pcm_fifo_read(fifo, pcm, (frames - 1) * 4);
    size_t at = quietest_step(pcm, frames - 1);
    int16_t *f = pcm + at * 2;
    memmove(f + 4, f + 2, (frames - at - 2) * 4);
    f[2] = (int16_t)((f[0] + f[4]) / 2);
    f[3] = (int16_t)((f[1] + f[5]) / 2);
  }
  return frames;
}
