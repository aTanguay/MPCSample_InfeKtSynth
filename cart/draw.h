// SPDX-License-Identifier: AGPL-3.0-only
#include "type.h"
typedef const sample_screen_frame_t Canvas;
#define IVORY 0xffefd7
#define GOLD 0xffc075
#define INK 0x211f24
#define DIM 0xd1b6ae
static void rect(Canvas *f, int x, int y, int a, int b, unsigned color) {
    for (int j = y; j < y + b; j++)
        for (int i = x; i < x + a; i++)
            if ((unsigned)i < 320 && (unsigned)j < 218)
                f->pixels[j * f->stride + i] = color;
}
static const unsigned char *glyph(int size, int c) {
    c = (c >= 32 && c <= 126) ? c - 32 : 31;
    return size == 30 ? glyph30[c] : size == 24 ? glyph24[c] : size == 18 ? glyph18[c] : glyph14[c];
}
static int width_of(int size, const char *str) {
    int x = 0;
    while (*str)
        x += *glyph(size, *str++);
    return x;
}
static void label(Canvas *f, int cx, int y, int size, int width, const char *str, unsigned color) {
    while (width_of(size, str) > width && size > 14)
        size = size == 30 ? 24 : size == 24 ? 18 : 14;
    int x = cx - width_of(size, str) / 2;
    for (; *str; str++) {
        const unsigned char *g = glyph(size, *str);
        int advance = *g++;
        for (int j = 0; j < size + 6; j++)
            for (int i = 0; i < size; i++) {
                unsigned a = *g++;
                if (!a || (unsigned)(x + i) >= 320 || (unsigned)(y + j) >= 218)
                    continue;
                unsigned *dst = f->pixels + (y + j) * f->stride + x + i;
                if (a == 255)
                    *dst = color;
                else {
                    unsigned m = 0xff00ff, b = *dst;
                    *dst = ((((color & m) * a + (b & m) * (256 - a)) >> 8) & m) |
                           ((((color & 0xff00) * a + (b & 0xff00) * (256 - a)) >> 8) & 0xff00);
                }
            }
        x += advance;
    }
}
static void star(Canvas *f, int cx, int cy, int on) {
    int x[] = {0, 5, 17, 8, 11, 0, -11, -8, -17, -5}, y[] = {-17, -6, -5, 3, 15, 9, 15, 3, -5, -6};
    for (int j = -17; j <= 15; j++)
        for (int i = -17; i <= 17; i++) {
            int in = 0;
            for (int a = 0, b = 9; a < 10; b = a++)
                if ((y[a] > j) != (y[b] > j) && i < x[a] + (j - y[a]) * (x[b] - x[a]) / (y[b] - y[a]))
                    in = !in;
            if (in)
                rect(f, cx + i, cy + j, 1, 1, on ? GOLD : 0x62565a);
        }
}
static const char *actions[] = {
    "Save As New",        "Overwrite User Patch", "Rename", "Add to Favorites",
    "Revert to Original", "Delete User Patch",    "Cancel"};
static bool cart_draw(const void *plugin, Canvas *f) {
    if (!f || !f->pixels || f->width < 320 || f->height < 218 || f->stride < 320)
        return false;
    wrap_t *w = ((const AEffect *)plugin)->object;
    Panel *p = w->cart;
    flush_pend0(&w->fx);
    pthread_mutex_lock(&catalog);
    finish_job(w);
    read_knobs(w, f);
    int id = current_id(w), on = shelf.stars[id], ids[TOTAL], n = favorite_ids(ids), pos = 0;
    for (int i = 0; i < n; i++)
        if (ids[i] == id)
            pos = i + 1;
    char code[16], buf[48];
    snprintf(code, sizeof code, "%c%03d", CART_BANKS[id / CART_SIZE], 1 + id % CART_SIZE);
    rect(f, 0, 0, 320, 218, CART_RED);
    rect(f, 7, 40, 306, 150, INK);
    rect(f, 7, 39, 306, 2, 0xe16a52);
    label(f, 51, 4, 24, 95, CART_PRODUCT, IVORY);
    label(f, 180, 9, 18, 144,
          p->mode == HOME   ? "PATCH LIBRARY"
          : p->mode == MENU ? "LIBRARY MENU"
          : p->mode == NAME ? "PATCH NAME"
                            : "CONFIRM",
          IVORY);
    label(f, 286, 10, 14, 50, code, GOLD);
    const char *foot = "Shift + turn   /   Library menu";
    if (p->mode == HOME) {
        label(f, 160, 50, 30, 292, patch_name(id), IVORY);
        rect(f, 21, 99, 278, 1, 0x62565a);
        for (int k = 0; k < 3; k++) {
            if (k)
                rect(f, 11 + 100 * k, 112, 1, 63, 0x58454b);
            label(f, 60 + 100 * k, 108, 14, 96, k == 0 ? "PATCH" : k == 1 ? "STAR" : "FAVORITES", DIM);
        }
        label(f, 60, 135, 24, 95, code, GOLD);
        star(f, 160, 149, on);
        if (pos)
            snprintf(buf, sizeof buf, "%d / %d", pos, n);
        else
            snprintf(buf, sizeof buf, "- / %d", n);
        label(f, 260, 135, 24, 94, buf, GOLD);
        if (p->status[0])
            foot = p->status;
        else if (f->shift)
            foot = "Turn wheel to open menu";
        else
            foot = p->favorites ? "Wheel  /  favorites      K1  /  all"
                                : "Wheel  /  patch     +/-  bank     Push  /  menu";
    } else if (p->mode == MENU) {
        int start = p->row < 2 ? 0 : p->row > 4 ? 2 : p->row - 2;
        for (int i = 0; i < 5; i++) {
            int row = start + i, focus = p->row == row;
            if (focus)
                rect(f, 12, 44 + i * 29, 296, 28, GOLD);
            label(f, 160, 46 + i * 29, 18, 290,
                  row == FAVORITE && on ? "Remove from Favorites" : actions[row], focus ? INK : IVORY);
        }
        foot = "Turn to choose   /   Push to select";
    } else if (p->mode == NAME) {
        snprintf(buf, sizeof buf, "U%03d", p->slot + 1);
        label(f, 160, 49, 18, 300, buf, DIM);
        for (int i = 0; i < NAME_LEN; i++) {
            int x = 28 + 22 * i, active = i == p->cursor;
            if (active)
                rect(f, x, 82, 22, 36, GOLD);
            char c[] = {active && p->letter < DONE ? letters[p->letter] : p->name[i], 0};
            label(f, x + 11, 87, 24, 22, c, active ? INK : IVORY);
        }
        label(f, 160, 141, 18, 290,
              p->letter == DONE  ? "Done"
              : p->letter > DONE ? "Cancel"
                                 : "Push for next letter",
              GOLD);
        foot = "Turn + push   /   Shift + turn for Done";
    } else {
        label(f, 160, 50, 24, 288, actions[p->action], IVORY);
        if (p->slot >= 0)
            snprintf(buf, sizeof buf, "U%03d   %s", p->slot + 1,
                     p->action == SAVE_AS || p->action == RENAME_ITEM ? p->name : p->prior.name);
        else
            snprintf(buf, sizeof buf, "%s   %s", code, patch_name(id));
        label(f, 160, 91, 18, 296, buf, DIM);
        rect(f, p->yes ? 164 : 28, 132, 128, 40, GOLD);
        label(f, 92, 140, 18, 120, "Cancel", p->yes ? IVORY : INK);
        label(f, 228, 140, 18, 120,
              p->action == REMOVE   ? "Delete"
              : p->action == REVERT ? "Revert"
                                    : "Save",
              p->yes ? INK : IVORY);
        foot = "Turn right and push to confirm";
    }
    label(f, 160, 194, 14, 304, foot, IVORY);
    pthread_mutex_unlock(&catalog);
    return true;
}
