/*
 * Draws the duskswitch icon, a monitor with a sun and a moon, using signed distance
 * functions with analytic antialiasing on a 256-unit canvas.
 *   ICON_APP    application (screen half light with a sun, half dark with a moon)
 *   ICON_LIGHT  tray, light theme (large sun over the top-right corner)
 *   ICON_DARK   tray, dark theme (large moon over the top-right corner)
 * Used by gen_icon.c (the .exe icon) and duskswitch.c (window and tray, at exact size).
 */
#ifndef ICON_H
#define ICON_H

#include <math.h>

enum { ICON_APP, ICON_LIGHT, ICON_DARK };

typedef struct { float r, g, b; } icon_color;

static float sd_box(float x, float y, float cx, float cy, float hx, float hy, float r)
{
    float qx = fabsf(x - cx) - (hx - r), qy = fabsf(y - cy) - (hy - r);
    float ax = fmaxf(qx, 0), ay = fmaxf(qy, 0);
    return sqrtf(ax * ax + ay * ay) + fminf(fmaxf(qx, qy), 0) - r;
}

static float sd_circle(float x, float y, float cx, float cy, float r)
{
    return hypotf(x - cx, y - cy) - r;
}

static float sd_segment(float x, float y, float ax, float ay, float bx, float by, float r)
{
    float px = x - ax, py = y - ay, dx = bx - ax, dy = by - ay;
    float t = fmaxf(0, fminf(1, (px * dx + py * dy) / (dx * dx + dy * dy)));
    return hypotf(px - t * dx, py - t * dy) - r;
}

static float sd_sun(float x, float y, float cx, float cy, float r, int rays)
{
    float d = sd_circle(x, y, cx, cy, r);
    if (rays)
        for (int i = 0; i < 8; i++) {
            float a = i * 3.14159265f / 4, c = cosf(a), s = sinf(a);
            d = fminf(d, sd_segment(x, y, cx + c * (r + 9), cy + s * (r + 9),
                                    cx + c * (r + 19), cy + s * (r + 19), 4.5f));
        }
    return d;
}

static float sd_moon(float x, float y, float cx, float cy, float r)
{
    return fmaxf(sd_circle(x, y, cx, cy, r),
                 -sd_circle(x, y, cx + r * 0.45f, cy - r * 0.35f, r * 0.85f));
}

/* Paints a layer over c (premultiplied RGBA). */
static void icon_layer(float c[4], float d, icon_color col, float step)
{
    float a = fmaxf(0, fminf(1, 0.5f - d / step));
    c[0] = col.r * a + c[0] * (1 - a);
    c[1] = col.g * a + c[1] * (1 - a);
    c[2] = col.b * a + c[2] * (1 - a);
    c[3] = a + c[3] * (1 - a);
}

/* Writes size*size BGRA pixels (straight alpha), top row first.
 * light_frame draws the monitor frame light, so it stands out on a dark taskbar. */
static void draw_icon(int kind, int light_frame, int size, unsigned char *bgra)
{
    static const icon_color DARK_FRAME = { 0.19f, 0.21f, 0.24f }, LIGHT_FRAME = { 0.82f, 0.84f, 0.87f },
                            LIGHT_SCREEN = { 0.87f, 0.91f, 0.96f }, DARK_SCREEN = { 0.11f, 0.16f, 0.27f },
                            SUN = { 0.97f, 0.71f, 0.00f }, MOON = { 0.95f, 0.96f, 0.97f };
    icon_color frame = light_frame ? LIGHT_FRAME : DARK_FRAME;
    float step = 256.0f / size;
    int rays = size >= 32;
    float gap = fmaxf(12, step * 1.1f); /* clear ring between the sun or moon and the monitor */

    for (int y = 0; y < size; y++)
        for (int x = 0; x < size; x++) {
            float u = (x + 0.5f) * step, v = (y + 0.5f) * step, c[4] = { 0, 0, 0, 0 };

            if (kind == ICON_APP) {
                float screen = sd_box(u, v, 128, 116, 100, 66, 8);
                float cut = ((u - 128) + (v - 116) * 1.5f) / 1.8f;
                icon_layer(c, sd_box(u, v, 128, 210, 18, 16, 0), frame, step);
                icon_layer(c, sd_box(u, v, 128, 236, 64, 10, 10), frame, step);
                icon_layer(c, sd_box(u, v, 128, 118, 120, 86, 22), frame, step);
                icon_layer(c, screen, LIGHT_SCREEN, step);
                icon_layer(c, fmaxf(screen, -cut), DARK_SCREEN, step);
                icon_layer(c, sd_sun(u, v, 82, 92, 28, rays), SUN, step);
                icon_layer(c, sd_moon(u, v, 172, 142, 30), MOON, step);
            } else {
                float sky;
                if (kind == ICON_DARK)
                    sky = sd_moon(u, v, 192, 62, 58);
                else
                    sky = rays ? sd_sun(u, v, 190, 66, 38, 1) : sd_circle(u, v, 196, 60, 52);
                float keep = gap - sky; /* > 0 inside the ring around the sun or moon */
                icon_layer(c, fmaxf(sd_box(u, v, 108, 222, 16, 12, 0), keep), frame, step);
                icon_layer(c, fmaxf(sd_box(u, v, 108, 244, 50, 9, 9), keep), frame, step);
                icon_layer(c, fmaxf(sd_box(u, v, 108, 140, 100, 72, 18), keep), frame, step);
                icon_layer(c, fmaxf(sd_box(u, v, 108, 138, 84, 56, 6), keep),
                           kind == ICON_DARK ? DARK_SCREEN : LIGHT_SCREEN, step);
                icon_layer(c, sky, kind == ICON_DARK ? MOON : SUN, step);
            }

            unsigned char *p = bgra + (y * size + x) * 4;
            float a = c[3] > 0 ? c[3] : 1;
            p[0] = (unsigned char)(c[2] / a * 255 + 0.5f);
            p[1] = (unsigned char)(c[1] / a * 255 + 0.5f);
            p[2] = (unsigned char)(c[0] / a * 255 + 0.5f);
            p[3] = (unsigned char)(c[3] * 255 + 0.5f);
        }
}

#endif
