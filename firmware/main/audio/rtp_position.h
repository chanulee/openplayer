// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
// Copyright (c) 2026 Lovelace Inc.
#pragma once
#include <stdint.h>

// RTP timestamp reached `elapsed_us` after the anchor. RTP time is modulo
// 2^32, so any elapsed time is valid; do not clamp it.
static inline uint32_t rtp_position_after(uint32_t anchor_rtp,
                                          int64_t elapsed_us, int sample_rate) {
  if (elapsed_us < 0) {
    elapsed_us = 0;
  }
  return anchor_rtp + (uint32_t)(elapsed_us * sample_rate / 1000000LL);
}
