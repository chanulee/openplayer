// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
// Copyright (c) 2026 Lovelace Inc.
#pragma once

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

/**
 * The current track's cover image, as sent by the source (Bluetooth AVRCP
 * Cover Art). Kept in PSRAM, at most COVER_ART_MAX_BYTES. The web UI shows it
 * from /api/cover; when there is none the UI looks the cover up online.
 */

#define COVER_ART_MAX_BYTES (96 * 1024)

/** Forget the current image (track changed, phone disconnected). */
void cover_art_clear(void);

/** Start receiving a new image; drops any partial one. */
void cover_art_begin(void);

/**
 * Add received bytes. Safe to call from the Bluetooth callback: it only
 * copies into a PSRAM buffer. Returns false if the image is too large.
 */
bool cover_art_append(const uint8_t *data, size_t len);

/** Finish the image: publish it when ok, drop it otherwise. */
void cover_art_finish(bool ok);

/** Version of the published image, 0 when there is none. */
uint32_t cover_art_version(void);

/**
 * Copy the published image into a new PSRAM buffer (caller frees).
 * Returns NULL when there is no image.
 */
uint8_t *cover_art_copy(size_t *len, uint32_t *version);

/** Release the PSRAM buffers (Bluetooth turned off). */
void cover_art_release(void);
