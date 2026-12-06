#pragma once

#include "esp_err.h"
#include "esp_http_server.h"
#include <stddef.h>
#include <stdint.h>

/**
 * Perform OTA update from HTTP POST request containing raw firmware binary.
 * Does not restart - caller should send response then call esp_restart().
 *
 * @param req HTTP request with firmware in body
 * @return ESP_OK on success
 */
esp_err_t ota_start_from_http(httpd_req_t *req);

/**
 * Check an in-memory app image: size, magic, segment count and the appended
 * SHA-256 digest.
 */
esp_err_t ota_validate_image(const uint8_t *image, size_t len);
