// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
// Copyright (c) 2026 Lovelace Inc.
#pragma once

#include "cJSON.h"
#include "esp_err.h"
#include <stdbool.h>

/**
 * Automatic firmware updates from the project's GitHub releases.
 *
 * Every few hours the board asks GitHub for the latest release
 * (CONFIG_OPENPLAYER_UPDATE_REPO, tag "fw-v<version>"). When a newer
 * openplayer-<version>-ota.bin is published and automatic updates are on,
 * it is installed once nothing has played for a while, then the board
 * restarts. The web UI can also check and install on request.
 *
 * The image is downloaded into PSRAM on a PSRAM-stack task (TLS buffers are
 * in PSRAM too), validated, and only then written to flash from a short
 * internal-stack task, so the update needs almost no internal DRAM.
 */

/** Start the periodic check (call once; checks run only while online). */
esp_err_t auto_update_start(void);

/** Ask GitHub now. Returns ESP_ERR_INVALID_STATE if a job is running. */
esp_err_t auto_update_check_now(void);

/** Download and install the available update now (restarts on success). */
esp_err_t auto_update_install_now(void);

/** Turn automatic installation on or off (saved in NVS). */
esp_err_t auto_update_set_enabled(bool enabled);

/** True while a check, download or install is running. */
bool auto_update_busy(void);

/** Status for /api/update: adds fields to obj. */
void auto_update_status_json(cJSON *obj);

/**
 * Mark the running image as good once the board has been up and online for
 * a while, so the bootloader does not roll back to the previous one.
 */
void auto_update_confirm_image_later(void);
