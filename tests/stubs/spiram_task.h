// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
// Copyright (c) 2026 Lovelace Inc.
#pragma once
#include "freertos/task.h"
typedef struct { void *stack, *tcb; } spiram_task_mem_t;
static inline BaseType_t task_create_psram(void (*fn)(void *), const char *name, uint32_t stack, void *arg, unsigned prio, TaskHandle_t *out, int core) {
  (void)core; return xTaskCreate(fn, name, stack, arg, prio, out);
}
static inline void task_delete_self_psram(void) {}
static inline void task_free_spiram(spiram_task_mem_t *mem) { (void)mem; }
