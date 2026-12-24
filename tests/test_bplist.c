// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
// Copyright (c) 2026 Lovelace Inc.
// Binary plists come from the network before pairing: a real SETUP must still
// parse, and no damaged one may read out of bounds or run for long.
#include <string.h>
static size_t copy_str(char *d, const char *s, size_t n) {
  size_t l = strlen(s);
  if (n) { size_t c = l < n - 1 ? l : n - 1; memcpy(d, s, c); d[c] = 0; }
  return l;
}
#undef strlcpy
#define strlcpy copy_str
#include "../firmware/main/plist/bplist_parser.c"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <time.h>

// {timingProtocol: "PTP", et: 1, rate: 1.5, ekey: 48 bytes, streams: [{type:
//  103, ct: 4, sr: 44100, spf: 1024, shk: 32 bytes, controlPort: 6001}]}
static const uint8_t setup[] = {
    98, 112, 108, 105, 115, 116, 48, 48, 213, 1, 2, 3, 4, 5, 6, 7, 8, 9, 23,
    84, 101, 107, 101, 121, 82, 101, 116, 84, 114, 97, 116, 101, 87, 115, 116,
    114, 101, 97, 109, 115, 94, 116, 105, 109, 105, 110, 103, 80, 114, 111,
    116, 111, 99, 111, 108, 79, 16, 48, 0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11,
    12, 13, 14, 15, 16, 17, 18, 19, 20, 21, 22, 23, 24, 25, 26, 27, 28, 29,
    30, 31, 32, 33, 34, 35, 36, 37, 38, 39, 40, 41, 42, 43, 44, 45, 46, 47,
    16, 1, 35, 63, 248, 0, 0, 0, 0, 0, 0, 161, 10, 214, 11, 12, 13, 14, 15,
    16, 17, 18, 19, 20, 21, 22, 91, 99, 111, 110, 116, 114, 111, 108, 80, 111,
    114, 116, 82, 99, 116, 83, 115, 104, 107, 83, 115, 112, 102, 82, 115, 114,
    84, 116, 121, 112, 101, 17, 23, 113, 16, 4, 79, 16, 32, 0, 1, 2, 3, 4, 5,
    6, 7, 8, 9, 10, 11, 12, 13, 14, 15, 16, 17, 18, 19, 20, 21, 22, 23, 24,
    25, 26, 27, 28, 29, 30, 31, 17, 4, 0, 17, 172, 68, 16, 103, 83, 80, 84,
    80, 8, 19, 24, 27, 32, 40, 55, 106, 108, 117, 119, 132, 144, 147, 151,
    155, 158, 163, 166, 168, 203, 206, 209, 211, 0, 0, 0, 0, 0, 0, 1, 1, 0, 0,
    0, 0, 0, 0, 0, 24, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 215};

static void parse_all(const uint8_t *data, size_t len) {
  uint8_t *p = malloc(len ? len : 1); // exact size, so ASan sees any overrun
  memcpy(p, data, len);
  uint8_t out[64];
  char str[32];
  size_t n, a, b, c;
  int64_t i;
  double d;
  bplist_kv_info_t kv[16];
  bplist_find_data(p, len, "ekey", out, sizeof(out), &n);
  bplist_find_data_deep(p, len, "nope", out, sizeof(out), &n);
  bplist_find_int(p, len, "et", &i);
  bplist_find_real(p, len, "rate", &d);
  bplist_find_string(p, len, "timingProtocol", str, sizeof(str));
  if (bplist_get_streams_count(p, len, &n)) {
    assert(n <= MAX_STREAMS);
    for (size_t s = 0; s < n + 1; s++) {
      bplist_get_stream_info(p, len, s, &i, &a, &b, &c);
      bplist_get_stream_kv_info(p, len, s, kv, 16, &a);
    }
  }
  bplist_find_stream_crypto(p, len, 103, out, sizeof(out), &a, out, 16, &b, out, 32, &c);
  free(p);
}

// Header, objects, one-byte offset table and trailer
static size_t build(uint8_t *o, const uint8_t *objects, size_t len, const uint8_t *offsets, size_t count, uint64_t claimed, uint64_t top) {
  memcpy(o, "bplist00", 8);
  memcpy(o + 8, objects, len);
  memcpy(o + 8 + len, offsets, count);
  uint8_t *t = o + 8 + len + count;
  memset(t, 0, 32);
  t[6] = t[7] = 1;
  for (int i = 0; i < 8; i++) {
    t[8 + i] = (uint8_t)(claimed >> (56 - 8 * i));
    t[16 + i] = (uint8_t)(top >> (56 - 8 * i));
  }
  t[31] = (uint8_t)(8 + len);
  return 8 + len + count + 32;
}

int main(void) {
  uint8_t out[64];
  char str[32];
  size_t n = 0, ekey, eiv, shk;
  int64_t v = 0;
  double d = 0;
  const size_t len = sizeof(setup);
  assert(bplist_find_string(setup, len, "timingProtocol", str, sizeof(str)) && !strcmp(str, "PTP"));
  assert(bplist_find_int(setup, len, "et", &v) && v == 1);
  assert(bplist_find_real(setup, len, "rate", &d) && d == 1.5);
  assert(bplist_find_data(setup, len, "ekey", out, sizeof(out), &n) && n == 48 && out[47] == 47);
  assert(bplist_find_data_deep(setup, len, "shk", out, sizeof(out), &n) && n == 32 && out[31] == 31);
  assert(bplist_get_streams_count(setup, len, &n) && n == 1);
  assert(bplist_get_stream_info(setup, len, 0, &v, &ekey, &eiv, &shk) && v == 103 && shk == 32);
  bplist_kv_info_t kv[16];
  assert(bplist_get_stream_kv_info(setup, len, 0, kv, 16, &n) && n == 6);

  uint8_t p[256];
  // Object index far outside the table
  size_t l = build(p, (uint8_t[]){0xD0}, 1, (uint8_t[]){8}, 1, 1, 0x10000000);
  parse_all(p, l);
  assert(!bplist_find_int(p, l, "x", &v));
  // More objects claimed than there is room for
  l = build(p, (uint8_t[]){0xD0}, 1, (uint8_t[]){8}, 1, UINT64_MAX, 0);
  parse_all(p, l);
  // Dictionary count whose byte size wraps to zero
  l = build(p, (uint8_t[]){0xDF, 0x13, 0x80, 0, 0, 0, 0, 0, 0, 0}, 10, (uint8_t[]){8}, 1, 1, 0);
  parse_all(p, l);
  assert(!bplist_find_int(p, l, "x", &v));
  // {streams: [...]} claiming 4 billion streams
  l = build(p, (uint8_t[]){0xD1, 1, 2, 0x57, 's', 't', 'r', 'e', 'a', 'm', 's', 0xAF, 0x12, 0xFF, 0xFF, 0xFF, 0xF0}, 17, (uint8_t[]){8, 11, 19}, 3, 3, 0);
  assert(bplist_get_streams_count(p, l, &n) && n == MAX_STREAMS);
  parse_all(p, l);
  // Array of 14 references to itself: 14^11 visits without a budget
  uint8_t self[15] = {0xAE};
  l = build(p, self, 15, (uint8_t[]){8}, 1, 1, 0);
  clock_t start = clock();
  parse_all(p, l);
  assert(clock() - start < CLOCKS_PER_SEC);

  // Damaged copies of the real one: random bytes, and every length
  for (size_t cut = 0; cut <= len; cut++) parse_all(setup, cut);
  srand(1);
  for (int round = 0; round < 60000; round++) {
    uint8_t bad[sizeof(setup)];
    memcpy(bad, setup, len);
    for (int k = rand() % 4; k >= 0; k--) bad[8 + (size_t)rand() % (len - 8)] = (uint8_t)(rand() >> 7);
    parse_all(bad, len);
  }
  puts("Binary plist tests passed");
}
