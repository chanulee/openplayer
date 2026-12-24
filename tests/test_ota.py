# SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
# Copyright (c) 2026 Lovelace Inc.
"""Exercise the OTA handler without ESP32 hardware."""
import ast
import json
from pathlib import Path
import subprocess
import tempfile
import types
import unittest
from unittest.mock import patch

ROOT = Path(__file__).resolve().parents[1]


class OtaRecoveryTest(unittest.TestCase):
    def test_handler_failure_and_success_paths(self):
        source = (ROOT / 'firmware/main/network/web_server.c').read_text()
        handler = 'static esp_err_t ota_update_handler' + source.split(
            'static esp_err_t ota_update_handler', 1)[1].split('\nstatic ', 1)[0]
        harness = r'''
#include <assert.h>
#include <stddef.h>
typedef int esp_err_t;
typedef struct { int content_len; } httpd_req_t;
#define ESP_OK 0
#define ESP_FAIL -1
#define HTTPD_400_BAD_REQUEST 400
#define HTTPD_500_INTERNAL_SERVER_ERROR 500
#define ESP_LOGI(...) ((void)0)
#define ESP_LOGE(...) ((void)0)
#define pdMS_TO_TICKS(x) (x)
#define OTA_MAX_BYTES 5000
#define HTTPD_413_CONTENT_TOO_LARGE 413
static int busy;
static int auto_update_busy(void) { return busy; }
static int stops, starts, updates, reboots, status, sends, update_err, restart_err;
static const char *esp_err_to_name(int err) { assert(err == update_err); return "OTA error"; }
static void rtsp_server_stop(void) { ++stops; }
static int rtsp_server_start(void) { ++starts; return restart_err; }
static int ota_start_from_http(httpd_req_t *req) { (void)req; ++updates; return update_err; }
static int httpd_resp_send_err(httpd_req_t *req, int code, const char *msg) {
  (void)req; (void)msg; status = code; return 0;
}
static void httpd_resp_sendstr(httpd_req_t *req, const char *msg) {
  (void)req; (void)msg; ++sends;
}
static void vTaskDelay(int ticks) { (void)ticks; }
static void esp_restart(void) { ++reboots; }
'''
        cases = r'''
int main(void) {
  httpd_req_t req = {0};
  assert(ota_update_handler(&req) == ESP_FAIL);
  assert(status == 400 && stops == 0 && starts == 0 && updates == 0);
  /* Oversized file, or the automatic update already writing the slot. */
  req.content_len = 5001;
  assert(ota_update_handler(&req) == ESP_FAIL && status == 413);
  req.content_len = 4096;
  busy = 1;
  assert(ota_update_handler(&req) == ESP_FAIL && status == 400);
  assert(stops == 0 && updates == 0);
  busy = 0;
  /* Invalid image, interrupted upload, and inability to restart the server. */
  for (int i = 1; i <= 3; ++i) {
    stops = starts = updates = reboots = sends = status = 0;
    update_err = i;
    restart_err = (i == 3) ? ESP_FAIL : ESP_OK;
    assert(ota_update_handler(&req) == ESP_FAIL);
    assert(stops == 1 && starts == 1 && updates == 1 && status == 500);
    assert(reboots == 0 && sends == 0);
  }
  stops = starts = updates = status = 0;
  update_err = 0;
  assert(ota_update_handler(&req) == ESP_OK);
  assert(stops == 1 && starts == 0 && updates == 1 && status == 0);
  assert(reboots == 1 && sends == 1);
}
'''
        with tempfile.TemporaryDirectory() as directory:
            path = Path(directory)
            (path / 'test.c').write_text(harness + handler + cases)
            subprocess.run(['clang', '-std=c11', '-Wall', '-Wextra', '-Werror',
                            str(path / 'test.c'), '-o', str(path / 'test')], check=True)
            subprocess.run([str(path / 'test')], check=True)
