// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
// Copyright (c) 2026 Lovelace Inc.
#pragma once

#include "cJSON.h"

/**
 * Watches internal RAM over long uptimes.
 *
 * Once a minute it samples free internal DRAM and the largest free block
 * (task stacks and TLS need contiguous internal RAM). It logs a summary every
 * hour. If memory stays too low or too fragmented for MEMORY_GUARD_LOW_MIN
 * minutes while nothing is playing, it restarts the speaker quietly, which
 * returns everything; the reason is kept across the restart and shown in
 * /api/system/info.
 */
void memory_guard_start(void);

/** Adds the guard's fields to the /api/system/info object. */
void memory_guard_status_json(cJSON *obj);
