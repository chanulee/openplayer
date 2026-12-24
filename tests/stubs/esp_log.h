// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
// Copyright (c) 2026 Lovelace Inc.
#pragma once
// Arguments stay type-checked and "used", nothing is printed.
#define STUB_LOG(tag, ...) do { (void)(tag); if (0) __builtin_printf(__VA_ARGS__); } while (0)
#define ESP_LOGE STUB_LOG
#define ESP_LOGW STUB_LOG
#define ESP_LOGI STUB_LOG
#define ESP_LOGD STUB_LOG
