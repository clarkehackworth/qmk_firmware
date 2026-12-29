// SPDX-License-Identifier: GPL-2.0-or-later
#include "quantum.h"
#include "key_stream.h"

#if defined(RGB_MATRIX_ENABLE)
#    include "raw_hid.h"
#    include "rgb_matrix.h"
#    include <lib/lib8tion/lib8tion.h>

#    define HEADER_SIZE 4

typedef struct {
    bool    indexed; // v[0] is a palette index, otherwise v is r, g, b
    uint8_t v[3];
} key_pixel_t;

typedef struct {
    key_pixel_t leds[RGB_MATRIX_LED_COUNT];
    uint8_t     palette[256][3];
} key_frame_t;

static key_frame_t back;
static key_frame_t front;
static bool        active       = false;
static bool        frame_is_new = false;
static uint16_t    frames_drawn = 0;
static uint32_t    last_packet  = 0;

void key_stream_receive(uint8_t *data, uint8_t length) {
    if (length < HEADER_SIZE) return;

    const uint8_t  op      = data[1] & ~KEY_STREAM_SHOW;
    const uint8_t  start   = data[2];
    const uint8_t  count   = data[3];
    const uint8_t *payload = &data[HEADER_SIZE];

    const uint16_t limit = op == key_stream_palette ? 256 : RGB_MATRIX_LED_COUNT;
    const uint16_t size  = op == key_stream_indexed ? count : count * 3;

    switch (op) {
        case key_stream_info:
            if (length < 6) return;
            data[2] = KEY_STREAM_VERSION;
            data[3] = RGB_MATRIX_LED_COUNT;
            data[4] = frames_drawn & 0xFF;
            data[5] = frames_drawn >> 8;
            raw_hid_send(data, length);
            return;
        case key_stream_release:
            active = false;
            return;
        case key_stream_indexed:
        case key_stream_rgb:
        case key_stream_palette:
            if (start + count > limit || size > length - HEADER_SIZE) return;
            break;
        default:
            return;
    }

    for (uint8_t i = 0; i < count; i++) {
        if (op == key_stream_indexed) {
            back.leds[start + i].indexed = true;
            back.leds[start + i].v[0]    = payload[i];
        } else if (op == key_stream_rgb) {
            back.leds[start + i].indexed = false;
            memcpy(back.leds[start + i].v, &payload[i * 3], 3);
        } else {
            memcpy(back.palette[start + i], &payload[i * 3], 3);
        }
    }

    last_packet = timer_read32();
    if (data[1] & KEY_STREAM_SHOW) {
        front        = back;
        active       = true;
        frame_is_new = true;
    }
}

// Runs once per refresh, after the normal effect was rendered and before the LEDs are updated
bool rgb_matrix_indicators_kb(void) {
    if (active && timer_elapsed32(last_packet) > KEY_STREAM_TIMEOUT_MS) {
        active = false;
    }

    if (active) {
        const uint8_t val = rgb_matrix_get_val();
        for (uint8_t i = 0; i < RGB_MATRIX_LED_COUNT; i++) {
            const key_pixel_t *led = &front.leds[i];
            const uint8_t     *rgb = led->indexed ? front.palette[led->v[0]] : led->v;
            rgb_matrix_set_color(i, scale8(rgb[0], val), scale8(rgb[1], val), scale8(rgb[2], val));
        }
        if (frame_is_new) {
            frame_is_new = false;
            frames_drawn++;
        }
    }

    // Keymap indicators still draw on top
    return rgb_matrix_indicators_user();
}
#endif
