// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
// Copyright (c) 2026 Lovelace Inc.
#include "auto_update.h"

#include "esp_app_desc.h"
#include "esp_app_format.h"
#include "esp_crt_bundle.h"
#include "esp_heap_caps.h"
#include "esp_http_client.h"
#include "esp_log.h"
#include "esp_ota_ops.h"
#include "esp_system.h"
#include "esp_timer.h"
#include "freertos/FreeRTOS.h"
#include "freertos/semphr.h"
#include "freertos/task.h"
#include "ota.h"
#include "rtsp_server.h"
#include "settings.h"
#include "spiram_task.h"
#include "web_server.h"
#include "wifi.h"
#include <stdio.h>
#include <string.h>
#include <sys/param.h>

static const char *TAG = "auto_update";

#define KEY_AUTO "auto_update"
#define TICK_US (60LL * 1000000)
#define FIRST_CHECK_US (3LL * 60 * 1000000)   // after coming online
#define CHECK_EVERY_US (6LL * 3600 * 1000000) // GitHub allows 60/h per IP
#define RETRY_US (1LL * 3600 * 1000000)       // after a failed check
#define IDLE_BEFORE_INSTALL_US (10LL * 60 * 1000000)
#define CONFIRM_AFTER_US (90LL * 1000000) // online this long = image is good
#define RELEASE_JSON_MAX (256 * 1024)
#define IMAGE_MAX (3 * 1024 * 1024) // one OTA slot

typedef enum {
  ST_IDLE,
  ST_CHECKING,
  ST_UP_TO_DATE,
  ST_AVAILABLE,
  ST_DOWNLOADING,
  ST_INSTALLING,
  ST_FAILED,
} state_t;

static const char *const STATE_NAMES[] = {
    "idle",        "checking",   "up_to_date", "available",
    "downloading", "installing", "failed"};

typedef enum { JOB_NONE, JOB_CHECK, JOB_INSTALL } job_t;

static SemaphoreHandle_t s_lock;
static esp_timer_handle_t s_timer;
static volatile bool s_busy;
static bool s_enabled = true;
static state_t s_state = ST_IDLE;

bool auto_update_busy(void) { return s_busy; }
static char s_latest[24];
static char s_url[512];
static char s_error[96];
static int s_progress;           // 0-100 while downloading
static int64_t s_last_check_us;  // 0 = never
static int64_t s_next_check_us;  // 0 = schedule when online
static int64_t s_idle_since_us;  // when playback last stopped
static int64_t s_online_since_us; // 0 = offline
static bool s_confirm_pending;
static char s_rolled_back[32]; // version that failed its trial on this board

static void set_state(state_t st, const char *error) {
  xSemaphoreTake(s_lock, portMAX_DELAY);
  s_state = st;
  snprintf(s_error, sizeof(s_error), "%s", error ? error : "");
  xSemaphoreGive(s_lock);
}

// "0.3.12" -> comparable integer; unknown parts count as 0.
static long version_key(const char *v) {
  int a = 0, b = 0, c = 0;
  sscanf(v, "%d.%d.%d", &a, &b, &c);
  return (long)a * 1000000L + (long)b * 1000L + c;
}

static bool is_redirect(int status) {
  return status == 301 || status == 302 || status == 303 || status == 307 ||
         status == 308;
}

/**
 * GET url into a PSRAM buffer (follows redirects). Updates s_progress when
 * track_progress is set. Caller frees *out with heap_caps_free.
 */
static esp_err_t http_get(const char *url, const char *accept, size_t max,
                          bool track_progress, uint8_t **out, size_t *out_len,
                          char *err, size_t err_len) {
  *out = NULL;
  *out_len = 0;
  esp_http_client_config_t cfg = {
      .url = url,
      .crt_bundle_attach = esp_crt_bundle_attach,
      .timeout_ms = 20000,
      .buffer_size = 6144,    // GitHub's signed asset redirects are long
      .buffer_size_tx = 2048, // and so is the next request line
      .user_agent = "openplayer",
      .keep_alive_enable = false,
  };
  esp_http_client_handle_t client = esp_http_client_init(&cfg);
  if (!client) {
    snprintf(err, err_len, "out of memory");
    return ESP_ERR_NO_MEM;
  }
  esp_http_client_set_header(client, "Accept", accept);

  esp_err_t ret = ESP_FAIL;
  int64_t length = -1;
  int status = 0;
  for (int hop = 0; hop < 6; hop++) {
    ret = esp_http_client_open(client, 0);
    if (ret != ESP_OK) {
      snprintf(err, err_len, "cannot reach %s", hop ? "download" : "GitHub");
      goto done;
    }
    length = esp_http_client_fetch_headers(client);
    status = esp_http_client_get_status_code(client);
    if (!is_redirect(status)) {
      break;
    }
    esp_http_client_set_redirection(client);
    esp_http_client_close(client);
  }
  if (status != 200) {
    snprintf(err, err_len, status == 404 ? "no public release found"
                                         : "server answered %d",
             status);
    ret = ESP_FAIL;
    goto done;
  }
  if (length > (int64_t)max) {
    snprintf(err, err_len, "file too large");
    ret = ESP_ERR_INVALID_SIZE;
    goto done;
  }

  size_t cap = length > 0 ? (size_t)length : 32 * 1024;
  uint8_t *buf = heap_caps_malloc(cap + 1, MALLOC_CAP_SPIRAM);
  if (!buf) {
    snprintf(err, err_len, "not enough memory");
    ret = ESP_ERR_NO_MEM;
    goto done;
  }
  size_t len = 0;
  while (true) {
    if (len == cap) {
      if (length > 0 || cap >= max) {
        break;
      }
      size_t grown = MIN(cap * 2, max);
      uint8_t *nb = heap_caps_realloc(buf, grown + 1, MALLOC_CAP_SPIRAM);
      if (!nb) {
        heap_caps_free(buf);
        snprintf(err, err_len, "not enough memory");
        ret = ESP_ERR_NO_MEM;
        goto done;
      }
      buf = nb;
      cap = grown;
    }
    int n = esp_http_client_read(client, (char *)buf + len, cap - len);
    if (n < 0) {
      heap_caps_free(buf);
      snprintf(err, err_len, "download interrupted");
      ret = ESP_FAIL;
      goto done;
    }
    if (n == 0) {
      break;
    }
    len += n;
    if (track_progress && length > 0) {
      s_progress = (int)(len * 100 / (size_t)length);
    }
  }
  if (length > 0 && len != (size_t)length) {
    heap_caps_free(buf);
    snprintf(err, err_len, "download incomplete");
    ret = ESP_FAIL;
    goto done;
  }
  buf[len] = 0;
  *out = buf;
  *out_len = len;
  ret = ESP_OK;

done:
  esp_http_client_close(client);
  esp_http_client_cleanup(client);
  return ret;
}

// Ask GitHub for the latest release; fills s_latest / s_url.
static esp_err_t check_release(void) {
  char url[160], err[96] = "";
  snprintf(url, sizeof(url), "https://api.github.com/repos/%s/releases/latest",
           CONFIG_OPENPLAYER_UPDATE_REPO);
  uint8_t *body;
  size_t len;
  esp_err_t ret = http_get(url, "application/vnd.github+json",
                           RELEASE_JSON_MAX, false, &body, &len, err,
                           sizeof(err));
  s_last_check_us = esp_timer_get_time();
  if (ret != ESP_OK) {
    set_state(ST_FAILED, err);
    return ret;
  }

  cJSON *json = cJSON_ParseWithLength((const char *)body, len);
  heap_caps_free(body);
  const cJSON *tag = cJSON_GetObjectItemCaseSensitive(json, "tag_name");
  const char *version = NULL;
  if (cJSON_IsString(tag) && strncmp(tag->valuestring, "fw-v", 4) == 0) {
    version = tag->valuestring + 4;
  }
  char asset_name[48] = "";
  if (version) {
    snprintf(asset_name, sizeof(asset_name), "openplayer-%s-ota.bin", version);
  }
  const char *download = NULL;
  const cJSON *asset;
  cJSON_ArrayForEach(asset,
                     cJSON_GetObjectItemCaseSensitive(json, "assets")) {
    const cJSON *name = cJSON_GetObjectItemCaseSensitive(asset, "name");
    const cJSON *dl =
        cJSON_GetObjectItemCaseSensitive(asset, "browser_download_url");
    if (cJSON_IsString(name) && cJSON_IsString(dl) &&
        strcmp(name->valuestring, asset_name) == 0) {
      download = dl->valuestring;
    }
  }
  if (!version || !download || strlen(download) >= sizeof(s_url)) {
    cJSON_Delete(json);
    set_state(ST_FAILED, "release has no firmware file");
    return ESP_FAIL;
  }

  const char *current = esp_app_get_description()->version;
  bool newer = version_key(version) > version_key(current);
  xSemaphoreTake(s_lock, portMAX_DELAY);
  snprintf(s_latest, sizeof(s_latest), "%s", version);
  snprintf(s_url, sizeof(s_url), "%s", download);
  xSemaphoreGive(s_lock);
  cJSON_Delete(json);
  set_state(newer ? ST_AVAILABLE : ST_UP_TO_DATE, NULL);
  ESP_LOGI(TAG, "Latest release %s, running %s%s", version, current,
           newer ? ": update available" : "");
  return ESP_OK;
}

// The downloaded file must be our own app at the advertised version.
static esp_err_t check_image(const uint8_t *img, size_t len,
                             const char *version) {
  if (ota_validate_image(img, len) != ESP_OK) {
    return ESP_ERR_INVALID_CRC;
  }
  size_t at = sizeof(esp_image_header_t) + sizeof(esp_image_segment_header_t);
  if (len < at + sizeof(esp_app_desc_t)) {
    return ESP_ERR_INVALID_SIZE;
  }
  const esp_app_desc_t *desc = (const esp_app_desc_t *)(img + at);
  const esp_app_desc_t *self = esp_app_get_description();
  if (desc->magic_word != ESP_APP_DESC_MAGIC_WORD ||
      strncmp(desc->project_name, self->project_name,
              sizeof(desc->project_name)) != 0 ||
      strncmp(desc->version, version, sizeof(desc->version)) != 0) {
    return ESP_ERR_INVALID_VERSION;
  }
  return ESP_OK;
}

typedef struct {
  const uint8_t *img;
  size_t len;
  esp_err_t err;
  SemaphoreHandle_t done;
} flash_job_t;

// Flash writes disable the cache, so they run on an internal-RAM stack.
static void flash_task(void *arg) {
  flash_job_t *job = arg;
  const esp_partition_t *part = esp_ota_get_next_update_partition(NULL);
  esp_ota_handle_t handle = 0;
  esp_err_t err = part ? esp_ota_begin(part, job->len, &handle)
                       : ESP_ERR_NOT_FOUND;
  for (size_t off = 0; err == ESP_OK && off < job->len; off += 4096) {
    err = esp_ota_write(handle, job->img + off, MIN(job->len - off, 4096));
  }
  if (err == ESP_OK) {
    err = esp_ota_end(handle);
  } else if (handle) {
    esp_ota_abort(handle);
  }
  if (err == ESP_OK) {
    err = esp_ota_set_boot_partition(part);
  }
  if (err == ESP_OK) {
    // restart from this internal stack: esp_restart disables the cache
    ESP_LOGW(TAG, "Update installed, restarting");
    vTaskDelay(pdMS_TO_TICKS(1500)); // lets the web UI see "installing"
    esp_restart();
  }
  job->err = err;
  xSemaphoreGive(job->done);
  vTaskDelete(NULL);
}

static esp_err_t install(void) {
  char url[sizeof(s_url)], version[sizeof(s_latest)], err[96] = "";
  xSemaphoreTake(s_lock, portMAX_DELAY);
  snprintf(url, sizeof(url), "%s", s_url);
  snprintf(version, sizeof(version), "%s", s_latest);
  xSemaphoreGive(s_lock);

  s_progress = 0;
  set_state(ST_DOWNLOADING, NULL);
  ESP_LOGI(TAG, "Downloading firmware %s", version);
  uint8_t *img;
  size_t len;
  esp_err_t ret = http_get(url, "application/octet-stream", IMAGE_MAX, true,
                           &img, &len, err, sizeof(err));
  if (ret != ESP_OK) {
    set_state(ST_FAILED, err);
    return ret;
  }
  if (check_image(img, len, version) != ESP_OK) {
    heap_caps_free(img);
    set_state(ST_FAILED, "downloaded file is not valid firmware");
    return ESP_ERR_INVALID_CRC;
  }

  set_state(ST_INSTALLING, NULL);
  rtsp_server_stop(); // nothing is playing; frees AirPlay's sockets too
  flash_job_t job = {.img = img, .len = len, .done = xSemaphoreCreateBinary()};
  if (!job.done ||
      xTaskCreate(flash_task, "upd_flash", 5120, &job, 5, NULL) != pdPASS) {
    if (job.done) {
      vSemaphoreDelete(job.done);
    }
    heap_caps_free(img);
    rtsp_server_start();
    set_state(ST_FAILED, "not enough memory to install");
    return ESP_ERR_NO_MEM;
  }
  xSemaphoreTake(job.done, portMAX_DELAY);
  vSemaphoreDelete(job.done);
  heap_caps_free(img);
  if (job.err != ESP_OK) {
    rtsp_server_start();
    set_state(ST_FAILED, "writing the update failed");
    ESP_LOGE(TAG, "Install failed: %s", esp_err_to_name(job.err));
    return job.err;
  }
  return ESP_OK; // not reached: flash_task restarts
}

static void worker_task(void *arg) {
  job_t job = (job_t)(intptr_t)arg;
  if (job == JOB_CHECK || s_state != ST_AVAILABLE) {
    set_state(ST_CHECKING, NULL);
    if (check_release() != ESP_OK) {
      s_next_check_us = esp_timer_get_time() + RETRY_US;
    }
  }
  if (job == JOB_INSTALL && s_state == ST_AVAILABLE) {
    install();
  }
  s_busy = false;
  task_delete_self_psram();
}

// TLS and HTTP need a deep stack but never touch flash: keep it in PSRAM.
static esp_err_t start_job(job_t job) {
  if (s_busy) {
    return ESP_ERR_INVALID_STATE;
  }
  if (!wifi_is_connected()) {
    set_state(ST_FAILED, "not connected to the internet");
    return ESP_ERR_INVALID_STATE;
  }
  s_busy = true;
  if (task_create_psram(worker_task, "auto_update", 10240,
                        (void *)(intptr_t)job, 3, NULL,
                        tskNO_AFFINITY) != pdPASS) {
    s_busy = false;
    return ESP_ERR_NO_MEM;
  }
  return ESP_OK;
}

static void confirm_task(void *arg) {
  (void)arg;
  if (esp_ota_mark_app_valid_cancel_rollback() == ESP_OK) {
    ESP_LOGI(TAG, "Running firmware confirmed");
  }
  vTaskDelete(NULL);
}

static void tick(void *arg) {
  (void)arg;
  int64_t now = esp_timer_get_time();
  if (!web_server_nowplaying_active()) {
    if (!s_idle_since_us) {
      s_idle_since_us = now;
    }
  } else {
    s_idle_since_us = 0;
  }
  if (!wifi_is_connected()) {
    s_online_since_us = 0;
    return;
  }
  if (!s_online_since_us) {
    s_online_since_us = now;
    if (!s_next_check_us) {
      s_next_check_us = now + FIRST_CHECK_US;
    }
  }
  if (s_confirm_pending && now - s_online_since_us >= CONFIRM_AFTER_US) {
    // marking writes otadata (flash): not from the esp_timer task
    if (xTaskCreate(confirm_task, "upd_confirm", 3072, NULL, 3, NULL) ==
        pdPASS) {
      s_confirm_pending = false;
    }
  }
  if (s_busy) {
    return;
  }
  if (now >= s_next_check_us) {
    if (start_job(JOB_CHECK) == ESP_OK) {
      s_next_check_us = now + CHECK_EVERY_US;
    } else {
      s_next_check_us = now + RETRY_US;
    }
    return;
  }
  // A release that crashed here would only crash again: leave it to the
  // "install now" button and wait for the next version.
  if (s_enabled && s_state == ST_AVAILABLE && s_idle_since_us &&
      strcmp(s_latest, s_rolled_back) != 0 &&
      now - s_idle_since_us >= IDLE_BEFORE_INSTALL_US) {
    start_job(JOB_INSTALL);
  }
}

void auto_update_confirm_image_later(void) {
  esp_ota_img_states_t st;
  const esp_partition_t *running = esp_ota_get_running_partition();
  s_confirm_pending = running &&
                      esp_ota_get_state_partition(running, &st) == ESP_OK &&
                      st == ESP_OTA_IMG_PENDING_VERIFY;
  if (s_confirm_pending) {
    ESP_LOGW(TAG, "New firmware on trial: confirmed after %d s online",
             (int)(CONFIRM_AFTER_US / 1000000));
  }
}

esp_err_t auto_update_start(void) {
  if (s_timer) {
    return ESP_OK;
  }
  s_lock = xSemaphoreCreateMutex();
  if (!s_lock) {
    return ESP_ERR_NO_MEM;
  }
  s_enabled = settings_get_u8(KEY_AUTO, 1) != 0;
  const esp_partition_t *bad = esp_ota_get_last_invalid_partition();
  esp_app_desc_t desc;
  if (bad && esp_ota_get_partition_description(bad, &desc) == ESP_OK) {
    snprintf(s_rolled_back, sizeof(s_rolled_back), "%.31s", desc.version);
    ESP_LOGW(TAG, "Firmware %s failed here and was rolled back", s_rolled_back);
  }
  const esp_timer_create_args_t args = {.callback = tick,
                                        .name = "auto_update"};
  esp_err_t err = esp_timer_create(&args, &s_timer);
  if (err == ESP_OK) {
    err = esp_timer_start_periodic(s_timer, TICK_US);
  }
  return err;
}

esp_err_t auto_update_check_now(void) {
  if (!s_lock) {
    return ESP_ERR_INVALID_STATE;
  }
  esp_err_t err = start_job(JOB_CHECK);
  if (err == ESP_OK) {
    s_next_check_us = esp_timer_get_time() + CHECK_EVERY_US;
  }
  return err;
}

esp_err_t auto_update_install_now(void) {
  return s_lock ? start_job(JOB_INSTALL) : ESP_ERR_INVALID_STATE;
}

esp_err_t auto_update_set_enabled(bool enabled) {
  s_enabled = enabled;
  return settings_set_u8(KEY_AUTO, enabled ? 1 : 0);
}

void auto_update_status_json(cJSON *obj) {
  if (!s_lock) {
    return;
  }
  xSemaphoreTake(s_lock, portMAX_DELAY);
  cJSON_AddStringToObject(obj, "current", esp_app_get_description()->version);
  cJSON_AddStringToObject(obj, "latest", s_latest);
  cJSON_AddStringToObject(obj, "state", STATE_NAMES[s_state]);
  cJSON_AddStringToObject(obj, "error", s_error);
  cJSON_AddNumberToObject(obj, "progress", s_progress);
  xSemaphoreGive(s_lock);
  cJSON_AddBoolToObject(obj, "auto", s_enabled);
  cJSON_AddBoolToObject(obj, "busy", s_busy);
  cJSON_AddNumberToObject(
      obj, "checked_ago_s",
      s_last_check_us ? (esp_timer_get_time() - s_last_check_us) / 1000000
                      : -1);
  cJSON_AddStringToObject(obj, "repo", CONFIG_OPENPLAYER_UPDATE_REPO);
}
