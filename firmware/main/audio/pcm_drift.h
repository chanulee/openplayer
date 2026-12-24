// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
// Copyright (c) 2026 Lovelace Inc.
#pragma once
#include "pcm_fifo.h"
#include <stdbool.h>
#include <stdint.h>

// Clock-drift servo for a source paced by a remote crystal (Bluetooth A2DP).
// It tracks the smoothed FIFO fill and, when that leaves a dead band around
// the target, drops or adds single frames at the quietest spot of a block
// until the fill is back at the target.
typedef struct {
  uint32_t target; // frames
  int64_t fill_q8; // smoothed fill, frames * 256
  uint32_t phase;  // frames read since the last trim
  int direction;   // +1 dropping frames, -1 adding frames, 0 idle
  uint32_t trims;
} pcm_drift_t;

void pcm_drift_init(pcm_drift_t *drift, uint32_t target_frames);
// Restart the measurement at the current fill (stream start, underrun).
void pcm_drift_reset(pcm_drift_t *drift, const pcm_fifo_t *fifo);
// Like pcm_fifo_read() for `frames` stereo frames, with at most one trim.
// The output length never changes because of a trim. Returns frames.
size_t pcm_drift_read(pcm_drift_t *drift, pcm_fifo_t *fifo, int16_t *pcm,
                      size_t frames);
