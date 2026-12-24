// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
// Copyright (c) 2026 Lovelace Inc.
#pragma once
#include "esp_http_server.h"
#include <stdbool.h>

// The web API has no login, so the browser's same-origin rule is what keeps
// other websites out. A page on the internet can still send a blind POST or
// open a WebSocket to a local address, or point its own name at it (DNS
// rebinding). This refuses both for /api/ and /ws/.

// host / origin: request headers, NULL when absent.
bool web_guard_allow(const char *host, const char *origin);

// httpd_register_uri_handler() with the check in front of /api/ and /ws/
// routes (their user_ctx is used). Pages, captive-portal probes and Spotify's
// own /spotify_info stay open.
esp_err_t web_guard_register(httpd_handle_t server, const httpd_uri_t *route);
