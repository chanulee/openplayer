// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
// Copyright (c) 2026 Lovelace Inc.
// Runs the real wifi.c against a tiny simulated radio: which access points
// exist, one connection attempt at a time, tasks and timers in virtual time.
#include <string.h>
#ifndef __APPLE__
static size_t strlcpy(char *d, const char *s, size_t n) {
  size_t l = strlen(s);
  if (n) { size_t c = l < n - 1 ? l : n - 1; memcpy(d, s, c); d[c] = 0; }
  return l;
}
#endif
#include "../firmware/main/network/wifi.c"
#include <assert.h>

const char WIFI_EVENT[] = "w", IP_EVENT[] = "i";
struct stub_timer { void (*cb)(void *); bool active; uint64_t due; };
static struct stub_timer timers[4];
static int ntimers, scans, connect_errors, task_errors;
static uint64_t now_us;
static struct { uint8_t bssid; int8_t rssi; bool up; } ap[2];
static bool started, attempt, link_up;
static uint8_t link_ap;
static wifi_config_t sta;
static wifi_mode_t mode = WIFI_MODE_STA;
static void (*task)(void *);
static const char *saved_ssid = "home";

// --- fakes
int64_t esp_timer_get_time(void) { return (int64_t)now_us; }
esp_err_t esp_timer_create(const esp_timer_create_args_t *a, esp_timer_handle_t *o) { *o = &timers[ntimers++]; (*o)->cb = a->callback; return ESP_OK; }
esp_err_t esp_timer_start_once(esp_timer_handle_t t, uint64_t us) { if (t->active) return ESP_FAIL; t->active = true; t->due = now_us + us; return ESP_OK; }
esp_err_t esp_timer_stop(esp_timer_handle_t t) { t->active = false; return ESP_OK; }
bool esp_timer_is_active(esp_timer_handle_t t) { return t->active; }
BaseType_t xTaskCreate(void (*fn)(void *), const char *n, uint32_t s, void *a, unsigned p, TaskHandle_t *o) {
  (void)n; (void)s; (void)a; (void)p; (void)o;
  if (task_errors > 0) { task_errors--; return pdFAIL; }
  assert(!task); task = fn; return pdPASS;
}
void vTaskDelete(TaskHandle_t t) { (void)t; }
void vTaskDelay(TickType_t t) { now_us += t * 10000ull; }
EventGroupHandle_t xEventGroupCreate(void) { return &mode; }
EventBits_t xEventGroupSetBits(EventGroupHandle_t g, EventBits_t b) { (void)g; return b; }
EventBits_t xEventGroupClearBits(EventGroupHandle_t g, EventBits_t b) { (void)g; return b; }
EventBits_t xEventGroupWaitBits(EventGroupHandle_t g, EventBits_t b, int c, int a, TickType_t t) { (void)g; (void)b; (void)c; (void)a; (void)t; return 0; }
esp_err_t esp_event_loop_create_default(void) { return ESP_OK; }
esp_err_t esp_event_handler_instance_register(esp_event_base_t b, int32_t i, void (*f)(void *, esp_event_base_t, int32_t, void *), void *a, esp_event_handler_instance_t *o) { (void)b; (void)i; (void)f; (void)a; (void)o; return ESP_OK; }
esp_err_t esp_netif_init(void) { return ESP_OK; }
esp_netif_t *esp_netif_create_default_wifi_sta(void) { return (esp_netif_t *)&mode; }
esp_netif_t *esp_netif_create_default_wifi_ap(void) { return (esp_netif_t *)&mode; }
esp_err_t esp_netif_set_hostname(esp_netif_t *n, const char *h) { (void)n; (void)h; return ESP_OK; }
esp_err_t esp_netif_get_ip_info(esp_netif_t *n, esp_netif_ip_info_t *i) { (void)n; i->ip.addr = 1; return ESP_OK; }
esp_err_t esp_read_mac(uint8_t *m, int t) { (void)t; memset(m, 0, 6); return ESP_OK; }
esp_err_t esp_wifi_init(const wifi_init_config_t *c) { (void)c; return ESP_OK; }
esp_err_t esp_wifi_deinit(void) { return ESP_OK; }
esp_err_t esp_wifi_start(void) { started = true; event_handler(NULL, WIFI_EVENT, WIFI_EVENT_STA_START, NULL); return ESP_OK; }
esp_err_t esp_wifi_stop(void) { started = false; return ESP_OK; }
esp_err_t esp_wifi_set_ps(int p) { (void)p; return ESP_OK; }
esp_err_t esp_wifi_set_mode(wifi_mode_t m) { mode = m; return ESP_OK; }
esp_err_t esp_wifi_get_mode(wifi_mode_t *m) { *m = mode; return ESP_OK; }
esp_err_t esp_wifi_set_config(wifi_interface_t i, wifi_config_t *c) { if (i == WIFI_IF_STA) sta = *c; return ESP_OK; }
esp_err_t esp_wifi_get_config(wifi_interface_t i, wifi_config_t *c) { assert(i == WIFI_IF_STA); *c = sta; return ESP_OK; }
esp_err_t esp_wifi_connect(void) {
  if (connect_errors > 0) { connect_errors--; return ESP_FAIL; }
  if (!started || !sta.sta.ssid[0]) return ESP_FAIL;
  attempt = true; return ESP_OK;
}
esp_err_t esp_wifi_disconnect(void) { return ESP_OK; }
esp_err_t esp_wifi_scan_start(const wifi_scan_config_t *c, bool b) { (void)c; (void)b; scans++; return ESP_OK; }
esp_err_t esp_wifi_scan_stop(void) { return ESP_OK; }
esp_err_t esp_wifi_scan_get_ap_num(uint16_t *n) { *n = (uint16_t)(ap[0].up + ap[1].up); return ESP_OK; }
esp_err_t esp_wifi_scan_get_ap_records(uint16_t *n, wifi_ap_record_t *r) {
  uint16_t k = 0;
  for (int i = 0; i < 2 && r; i++) if (ap[i].up) { memset(&r[k], 0, sizeof(*r)); r[k].bssid[0] = ap[i].bssid; r[k++].rssi = ap[i].rssi; }
  *n = k; return ESP_OK;
}
esp_err_t esp_wifi_set_max_tx_power(int8_t p) { (void)p; return ESP_OK; }
void led_set_network(led_network_t s) { (void)s; }
void led_event(led_event_t e) { (void)e; }
esp_err_t settings_get_device_name(char *n, size_t l) { strlcpy(n, "L", l); return ESP_OK; }
void settings_device_name_to_hostname(const char *n, char *o, size_t l) { strlcpy(o, n, l); }
esp_err_t settings_get_wifi_ssid(char *s, size_t l) { strlcpy(s, saved_ssid, l); return ESP_OK; }
esp_err_t settings_get_wifi_password(char *p, size_t l) { strlcpy(p, "password", l); return ESP_OK; }
esp_err_t settings_set_wifi_credentials(const char *s, const char *p) { (void)s; (void)p; return ESP_OK; }
uint8_t settings_get_u8(const char *k, uint8_t d) { (void)k; return d; }

static void lose_link(void) {
  wifi_event_sta_disconnected_t e = {.reason = 200};
  link_up = false;
  event_handler(NULL, WIFI_EVENT, WIFI_EVENT_STA_DISCONNECTED, &e);
}
static void run(int seconds) {
  uint64_t end = now_us + (uint64_t)seconds * 1000000;
  while (now_us < end) {
    now_us += 100000;
    if (task) { void (*fn)(void *) = task; task = NULL; fn(NULL); }
    if (attempt) {
      attempt = false;
      for (int i = 0; i < 2; i++)
        if (ap[i].up && !link_up && (!sta.sta.bssid_set || sta.sta.bssid[0] == ap[i].bssid)) { link_up = true; link_ap = ap[i].bssid; }
      if (link_up) { ip_event_got_ip_t e = {0}; event_handler(NULL, IP_EVENT, IP_EVENT_STA_GOT_IP, &e); }
      else lose_link();
    }
    for (int i = 0; i < ntimers; i++)
      if (timers[i].active && now_us >= timers[i].due) { timers[i].active = false; timers[i].cb(NULL); }
  }
}

int main(void) {
  ap[0].bssid = 0xA; ap[0].rssi = -40; ap[0].up = true;
  ap[1].bssid = 0xB; ap[1].rssi = -70; ap[1].up = true;
  wifi_init_apsta("setup", NULL);
  if (!started) esp_wifi_start();
  run(5);
  assert(wifi_is_connected() && link_ap == 0xA && sta.sta.bssid_set);

  ap[0].up = false; // the pinned access point disappears for good
  lose_link();
  run(30);
  assert(wifi_is_connected() && link_ap == 0xB);

  ap[1].up = false; // everything is off overnight, then a new router appears
  lose_link();
  run(8 * 3600);
  assert(!wifi_is_connected());
  ap[0].bssid = 0xC; ap[0].up = true;
  run(60);
  assert(wifi_is_connected() && link_ap == 0xC);

  connect_errors = 7; // connect calls that never start raise no event
  lose_link();
  run(300);
  assert(connect_errors == 0 && wifi_is_connected());

  ap[0].bssid = 0xD; task_errors = 1; // no RAM for the scan task
  lose_link();
  run(120);
  assert(task_errors == 0 && wifi_is_connected() && link_ap == 0xD);

  assert(wifi_test_off(20) == ESP_OK); // noise test: radio off on purpose
  lose_link();
  run(10);
  assert(!wifi_is_connected());
  run(30);
  assert(wifi_is_connected());

  memset(&sta, 0, sizeof(sta)); // no credentials: no endless retry or scan
  s_sta_connected = false; link_up = false;
  int before = scans;
  esp_wifi_start();
  run(600);
  assert(scans == before && !timers[0].active);
  puts("Wi-Fi retry tests passed");
}
