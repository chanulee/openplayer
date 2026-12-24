// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
// Copyright (c) 2026 Lovelace Inc.
#pragma once
// Just enough of ESP-IDF's Wi-Fi, event and netif APIs to compile wifi.c.
#include "esp_err.h"
#include "esp_timer.h"
#include "freertos/task.h"
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>

#define CONFIG_DEFAULT_AP_SSID "setup"
#define CONFIG_DEFAULT_AP_PASSWORD ""

#define ESP_ERROR_CHECK(x) do { if ((x) != ESP_OK) abort(); } while (0)
static inline const char *esp_err_to_name(esp_err_t e) { return e ? "ERR" : "OK"; }

#define pdFALSE 0
#define pdTRUE 1
#define BIT0 1u
#define BIT1 2u
#define BIT2 4u
typedef uint32_t EventBits_t;
typedef void *EventGroupHandle_t;
EventGroupHandle_t xEventGroupCreate(void);
EventBits_t xEventGroupSetBits(EventGroupHandle_t g, EventBits_t b);
EventBits_t xEventGroupClearBits(EventGroupHandle_t g, EventBits_t b);
EventBits_t xEventGroupWaitBits(EventGroupHandle_t g, EventBits_t b, int clear, int all, TickType_t t);

typedef const char *esp_event_base_t;
extern const char WIFI_EVENT[], IP_EVENT[];
enum { WIFI_EVENT_STA_START, WIFI_EVENT_STA_DISCONNECTED, WIFI_EVENT_AP_START, IP_EVENT_STA_GOT_IP };
#define ESP_EVENT_ANY_ID (-1)
typedef void *esp_event_handler_instance_t;
esp_err_t esp_event_loop_create_default(void);
esp_err_t esp_event_handler_instance_register(esp_event_base_t base, int32_t id, void (*fn)(void *, esp_event_base_t, int32_t, void *), void *arg, esp_event_handler_instance_t *out);

typedef struct { uint32_t addr; } esp_ip4_addr_t;
typedef struct { esp_ip4_addr_t ip; } esp_netif_ip_info_t;
typedef struct { esp_netif_ip_info_t ip_info; } ip_event_got_ip_t;
#define IPSTR "%u"
#define IP2STR(a) ((unsigned)(a)->addr)
typedef struct stub_netif esp_netif_t;
esp_err_t esp_netif_init(void);
esp_netif_t *esp_netif_create_default_wifi_sta(void);
esp_netif_t *esp_netif_create_default_wifi_ap(void);
esp_err_t esp_netif_set_hostname(esp_netif_t *n, const char *h);
esp_err_t esp_netif_get_ip_info(esp_netif_t *n, esp_netif_ip_info_t *i);

#define ESP_MAC_WIFI_STA 0
esp_err_t esp_read_mac(uint8_t *mac, int type);
#define MACSTR "%02x:%02x:%02x:%02x:%02x:%02x"
#define MAC2STR(m) (m)[0], (m)[1], (m)[2], (m)[3], (m)[4], (m)[5]

typedef enum { WIFI_MODE_STA = 1, WIFI_MODE_AP, WIFI_MODE_APSTA } wifi_mode_t;
typedef enum { WIFI_IF_STA, WIFI_IF_AP } wifi_interface_t;
enum { WIFI_AUTH_OPEN, WIFI_AUTH_WPA2_PSK, WIFI_AUTH_WPA_WPA2_PSK };
enum { WIFI_PS_NONE, WIFI_SCAN_TYPE_ACTIVE };
typedef struct {
  struct { uint8_t ssid[32], password[64], bssid[6]; bool bssid_set; struct { int authmode; } threshold; } sta;
  struct { uint8_t ssid[32], password[64]; uint8_t ssid_len, channel, max_connection; int authmode; } ap;
} wifi_config_t;
typedef struct { uint8_t bssid[6], ssid[33]; uint8_t primary; int8_t rssi; } wifi_ap_record_t;
typedef struct {
  uint8_t *ssid, *bssid, channel; bool show_hidden; int scan_type;
  struct { struct { uint32_t min, max; } active; } scan_time;
} wifi_scan_config_t;
typedef struct { uint8_t reason; } wifi_event_sta_disconnected_t;
typedef struct { int unused; } wifi_init_config_t;
#define WIFI_INIT_CONFIG_DEFAULT() {0}
esp_err_t esp_wifi_init(const wifi_init_config_t *c);
esp_err_t esp_wifi_deinit(void);
esp_err_t esp_wifi_start(void);
esp_err_t esp_wifi_stop(void);
esp_err_t esp_wifi_set_ps(int ps);
esp_err_t esp_wifi_set_mode(wifi_mode_t m);
esp_err_t esp_wifi_get_mode(wifi_mode_t *m);
esp_err_t esp_wifi_set_config(wifi_interface_t i, wifi_config_t *c);
esp_err_t esp_wifi_get_config(wifi_interface_t i, wifi_config_t *c);
esp_err_t esp_wifi_connect(void);
esp_err_t esp_wifi_disconnect(void);
esp_err_t esp_wifi_scan_start(const wifi_scan_config_t *c, bool block);
esp_err_t esp_wifi_scan_stop(void);
esp_err_t esp_wifi_scan_get_ap_num(uint16_t *n);
esp_err_t esp_wifi_scan_get_ap_records(uint16_t *n, wifi_ap_record_t *r);
esp_err_t esp_wifi_set_max_tx_power(int8_t p);
