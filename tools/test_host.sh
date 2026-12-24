#!/bin/sh
# SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
# Copyright (c) 2026 Lovelace Inc.
set -eu
cd "$(dirname "$0")/.."
build_dir=$(mktemp -d)
trap 'rm -rf "$build_dir"' EXIT
clang -std=c11 -Wall -Wextra -Werror -fsanitize=address,undefined \
  -I firmware/main/audio tests/test_pcm_capture.c firmware/main/audio/pcm_capture.c -o "$build_dir/capture"
"$build_dir/capture"
clang -std=c11 -Wall -Wextra -Werror -fsanitize=address,undefined \
  -I firmware/main/audio tests/test_pcm_fifo.c firmware/main/audio/pcm_fifo.c -o "$build_dir/fifo"
"$build_dir/fifo"
clang -std=c11 -Wall -Wextra -Werror -fsanitize=address,undefined \
  -O2 -I firmware/main/audio tests/test_pcm_drift.c firmware/main/audio/pcm_drift.c \
  firmware/main/audio/pcm_fifo.c -lm -o "$build_dir/drift"
"$build_dir/drift"
# These build the real network sources against stubs; IDF code uses GNU C and
# leaves callback arguments unused.
net_flags="-std=gnu11 -Wall -Wextra -Werror -Wno-unused-parameter -Wno-unused-function -fsanitize=address,undefined"
clang $net_flags -I tests/stubs -I firmware/main/network tests/test_ptp_clock.c -o "$build_dir/ptp"
"$build_dir/ptp"
keepidle=""
if [ "$(uname)" = Darwin ]; then keepidle="-DTCP_KEEPIDLE=TCP_KEEPALIVE"; fi
clang $net_flags $keepidle -I tests/stubs -I firmware/main/network \
  tests/test_socket_keepalive.c firmware/main/network/socket_utils.c -o "$build_dir/keepalive"
"$build_dir/keepalive"
clang $net_flags -I tests/stubs/wifi -I tests/stubs -I firmware/main/network -I firmware/main \
  tests/test_wifi_retry.c -o "$build_dir/wifi"
"$build_dir/wifi"
clang $net_flags -I tests/stubs -I firmware/main/network tests/test_web_guard.c -o "$build_dir/guard"
"$build_dir/guard"
clang $net_flags -O1 -I firmware/main/plist tests/test_bplist.c -o "$build_dir/bplist"
"$build_dir/bplist"
clang $net_flags -I tests/stubs -I firmware/main/audio tests/test_audio_buffer.c -o "$build_dir/buffer"
"$build_dir/buffer"
clang -std=c11 -Wall -Wextra -Werror -fsanitize=address,undefined \
  -DCONFIG_SPOTIFY_ENABLED=1 -DCONFIG_BT_A2DP_ENABLE=1 \
  -I tests/stubs -I firmware/main/audio -I firmware/main/rtsp -I firmware/main -I firmware/main/network \
  -I firmware/components/spotify tests/test_spotify_audio.c \
  firmware/main/audio/spotify_audio.c firmware/main/audio/pcm_fifo.c \
  firmware/main/audio/audio_source.c firmware/main/audio/audio_output_common.c -o "$build_dir/arbitration"
"$build_dir/arbitration"
clang++ -std=c++20 -Wall -Wextra -Werror -fsanitize=address,undefined \
  -I firmware/components/spotify tests/test_spotify_form.cpp \
  firmware/components/spotify/form_codec.cpp -o "$build_dir/form"
"$build_dir/form"
python3 -m unittest discover -s tests -v
