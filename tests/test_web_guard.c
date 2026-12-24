// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
// Copyright (c) 2026 Lovelace Inc.
// Which browsers may talk to /api/ and /ws/, and which routes are checked.
#include "../firmware/main/network/web_guard.c"
#include <assert.h>
#include <stdio.h>

static const char *host, *origin;
static int called, refused;
static httpd_uri_t added;
esp_err_t httpd_req_get_hdr_value_str(httpd_req_t *r, const char *name, char *buf, size_t n) {
  (void)r;
  const char *v = !strcmp(name, "Host") ? host : origin;
  if (!v) return ESP_ERR_NOT_FOUND;
  if (strlen(v) >= n) return ESP_FAIL; // truncated
  strcpy(buf, v);
  return ESP_OK;
}
esp_err_t httpd_resp_send_err(httpd_req_t *r, int code, const char *msg) { (void)r; (void)msg; refused = code; return ESP_OK; }
esp_err_t httpd_register_uri_handler(httpd_handle_t s, const httpd_uri_t *u) { (void)s; added = *u; return ESP_OK; }
static esp_err_t handler(httpd_req_t *r) { (void)r; called++; return ESP_OK; }

static bool request(const char *h, const char *o) {
  httpd_req_t req = {.user_ctx = added.user_ctx};
  host = h; origin = o; called = refused = 0;
  added.handler(&req);
  assert(called + (refused == 403) == 1);
  return called;
}

int main(void) {
  web_guard_register(NULL, &(httpd_uri_t){.uri = "/api/ota/update", .handler = handler});
  assert(request("192.168.1.216", NULL)); // curl, or a same-origin GET
  assert(request("192.168.1.216", "http://192.168.1.216"));
  assert(request("openplayer.local", "http://openplayer.local"));
  assert(request("OpenPlayer.local:80", "http://openplayer.local:80"));
  assert(request("openplayer", "http://openplayer"));
  assert(request("openplayer.fritz.box", "http://openplayer.fritz.box"));
  assert(request(NULL, NULL));
  // another website posting to the board
  assert(!request("192.168.1.216", "https://evil.example"));
  assert(!request("192.168.1.216", "http://192.168.1.216.evil.example"));
  assert(!request("192.168.1.216", "http://192.168.1.2"));
  assert(!request("192.168.1.216", "null"));
  assert(!request("192.168.1.216", ""));
  assert(!request(NULL, "http://192.168.1.216"));
  // DNS rebinding: its own name, resolved to the board
  assert(!request("evil.example", NULL));
  assert(!request("evil.example", "http://evil.example"));
  assert(!request("1.2.3.4.evil.example", NULL));
  assert(!request("1.2.3", NULL) && !request("1..2.3", NULL));
  assert(!request("", NULL) && !request(".local", NULL));
  char big[300];
  memset(big, 'a', sizeof(big) - 1);
  big[sizeof(big) - 1] = 0;
  assert(!request(big, NULL) && !request("192.168.1.216", big));

  web_guard_register(NULL, &(httpd_uri_t){.uri = "/ws/logs", .handler = handler, .is_websocket = true});
  httpd_req_t req = {0};
  assert(added.handler == handler);
  host = "192.168.1.216"; origin = "http://192.168.1.216";
  assert(added.ws_pre_handshake_cb(&req) == ESP_OK);
  origin = "https://evil.example";
  assert(added.ws_pre_handshake_cb(&req) != ESP_OK);

  web_guard_register(NULL, &(httpd_uri_t){.uri = "/hotspot-detect.html", .handler = handler});
  assert(added.handler == handler && request("captive.apple.com", NULL));
  puts("Web guard tests passed");
}
