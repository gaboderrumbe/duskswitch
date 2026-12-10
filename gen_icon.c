/*
 * Writes duskswitch.ico, the icon Explorer shows for duskswitch.exe.
 * The window and the tray draw their own at run time (icon.h).
 */
#include <stdio.h>
#include "icon.h"

static void u16(FILE *f, unsigned v) { fputc(v & 255, f); fputc(v >> 8 & 255, f); }
static void u32(FILE *f, unsigned v) { u16(f, v & 0xffff); u16(f, v >> 16); }

int main(void)
{
    static const int sizes[] = { 16, 24, 32, 48 };
    const int n = sizeof sizes / sizeof sizes[0];
    static unsigned char px[48 * 48 * 4];
    FILE *f = fopen("duskswitch.ico", "wb");
    if (!f) {
        perror("duskswitch.ico");
        return 1;
    }
    u16(f, 0);
    u16(f, 1);
    u16(f, n);
    unsigned pos = 6 + 16 * n;
    for (int i = 0; i < n; i++) {
        int t = sizes[i];
        unsigned bytes = 40 + t * t * 4 + (t + 31) / 32 * 4 * t;
        fputc(t, f); fputc(t, f); fputc(0, f); fputc(0, f);
        u16(f, 1);
        u16(f, 32);
        u32(f, bytes);
        u32(f, pos);
        pos += bytes;
    }
    for (int i = 0; i < n; i++) {
        int t = sizes[i];
        draw_icon(ICON_APP, 0, t, px);
        u32(f, 40);         /* BITMAPINFOHEADER */
        u32(f, t);
        u32(f, t * 2);      /* color plus mask */
        u16(f, 1);
        u16(f, 32);
        u32(f, 0);
        u32(f, t * t * 4);
        for (int k = 0; k < 4; k++)
            u32(f, 0);
        for (int y = t - 1; y >= 0; y--)
            fwrite(px + y * t * 4, 4, t, f);
        for (int k = 0; k < (t + 31) / 32 * 4 * t; k++)
            fputc(0, f);
    }
    fclose(f);
    return 0;
}
