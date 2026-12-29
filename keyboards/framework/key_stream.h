// SPDX-License-Identifier: GPL-2.0-or-later
#pragma once

#include <stdbool.h>
#include <stdint.h>

/*
 * Real-time per-key RGB streaming over raw HID. All state is in RAM.
 *
 * Packet (32 bytes): [KEY_STREAM_CMD, op | flags, start, count, 28 data bytes]
 *
 *   INFO     Replies [cmd, op, version, LED count, frames drawn (u16 LE)]
 *   INDEXED  data = count palette indices, for LEDs start.. (max 28)
 *   RGB      data = count * {r, g, b},     for LEDs start.. (max 9)
 *   PALETTE  data = count * {r, g, b},     for palette entries start.. (max 9)
 *   RELEASE  Return to the normal RGB effect
 *
 * INDEXED, RGB and PALETTE edit a hidden frame that persists between packets.
 * KEY_STREAM_SHOW on any of them displays it (count 0 is allowed).
 * Only INFO is answered. Out-of-range packets are ignored.
 */
#define KEY_STREAM_CMD 0x60 // Unused by VIA
#define KEY_STREAM_VERSION 1
#define KEY_STREAM_SHOW 0x80

enum key_stream_ops {
    key_stream_info = 0,
    key_stream_indexed,
    key_stream_rgb,
    key_stream_palette,
    key_stream_release,
};

// Return to the normal effect when no valid packet arrives for this long
#ifndef KEY_STREAM_TIMEOUT_MS
#    define KEY_STREAM_TIMEOUT_MS 1000
#endif

void key_stream_receive(uint8_t *data, uint8_t length);
