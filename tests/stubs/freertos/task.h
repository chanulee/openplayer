// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
// Copyright (c) 2026 Lovelace Inc.
#pragma once
#include "FreeRTOS.h"
typedef void *TaskHandle_t;
typedef int BaseType_t;
#define pdPASS 1
#define pdFAIL 0
#define tskNO_AFFINITY 0x7FFFFFFF
#define pdMS_TO_TICKS(ms) ((TickType_t)((ms) / 10))
#define portTICK_PERIOD_MS 10
BaseType_t xTaskCreate(void (*fn)(void *), const char *name, uint32_t stack, void *arg, unsigned prio, TaskHandle_t *out);
void vTaskDelete(TaskHandle_t task);
void vTaskDelay(TickType_t ticks);
TickType_t xTaskGetTickCount(void);
