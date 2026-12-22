// SPDX-License-Identifier: AGPL-3.0-only
#include "core.h"
#include "engine.h"
#include <stdio.h>
#include <stdlib.h>

#include "cart/state.h"
static void *create(const char *dir) {
    Part *p = calloc(1, sizeof *p);
    if (p)
        start(p);
    return p;
}
static void midi(void *v, const uint8_t *m, int n) {
    if (n >= 3)
        message(v, m[0], m[1] & 127, m[2] & 127);
}
static void set(void *v, const char *k, const char *val) {
    Part *p = v;
    if (!strcmp(k, "cart_user")) {
        int u = atoi(val);
        if (u >= 0 && u <= 128)
            p->user = u;
        return;
    }
    if (!strcmp(k, "state")) {
        int tmp[N], user;
        if (!cart_parse(val, tmp, &user))
            return;
        p->user = user;
        memcpy(p->data, factory[tmp[N - 3]], 277);
        for (int i = 0; i < N; i++)
            p->data[indices[i]] = tmp[i];
        apply(p);
        return;
    }
    for (int i = 0; i < N; i++)
        if (!strcmp(keys[i], k)) {
            double x = strtod(val, 0);
            if (x >= mins[i] && x <= maxs[i])
                change(p, i, (int)(x + .5));
            return;
        }
}
static int get(void *v, const char *k, char *out, int n) {
    Part *p = v;
    if (!strcmp(k, "cart_user"))
        return snprintf(out, n, "%d", p->user);
    if (!strcmp(k, "patch") || !strcmp(k, "state")) {
        int used = snprintf(out, n, "IK01");
        for (int i = 0; i < N && used < n; i++)
            used += snprintf(out + used, n - used, " %d", p->data[indices[i]]);
        if (p->user && used < n && !strcmp(k, "state"))
            used += snprintf(out + used, n - used, " U%d", p->user);
        return used < n ? used : 0;
    }
    if (!strncmp(k, "Program:", 8))
        return snprintf(out, n, "%s", titles[atoi(k + 8) & 255]);
    for (int i = 0; i < N; i++) {
        size_t len = strlen(keys[i]);
        if (strncmp(k, keys[i], len))
            continue;
        int x = p->data[indices[i]];
        if (!k[len])
            return snprintf(out, n, "%d", x);
        if (strcmp(k + len, "_display"))
            continue;
        if (indices[i] == 277)
            return snprintf(out, n, "%.4s", titles[x]);
        if (x < 128 && options[i][x])
            return snprintf(out, n, "%s", options[i][x]);
        return snprintf(out, n, "%d", x);
    }
    return 0;
}
static void render(void *v, int16_t *out, int n) {
    Part *p = v;
    for (int j = 0; j < n; j += 128) {
        audio(p);
        for (int i = 0; i < 128 && i < n - j; i++) {
            *out++ = (int16_t)(32767 * p->l[i]);
            *out++ = (int16_t)(32767 * p->r[i]);
        }
    }
}
static void pos(void *v, double ppq, double bpm, int playing, int frames) {
    Part *p = v;
    p->tempo = bpm;
    if (bpm < 20 || bpm > 400) {
        p->s.xclk_on = 0;
        p->s.xclk_per = p->s.xclk_pw = 0;
    }
}
static const mpc_engine_t table = {create, free, midi, set, get, render, NULL, pos};
const mpc_engine_t *mpc_engine(void) { return &table; }
