// SPDX-License-Identifier: AGPL-3.0-only
#include "bank.h"
#include "sample_screen.h"
#include "state.h"
#include "storage.h"
enum { HOME, MENU, NAME, CONFIRM };
enum { SAVE_AS, REPLACE, RENAME_ITEM, FAVORITE, REVERT, REMOVE, CANCEL };
typedef struct CartPanel {
    Writer writer;
    int busy, mode, row, action, yes, cursor, letter, source, slot;
    int pots[3], reset, favorites;
    char name[NAME_LEN + 1], status[42], original[PATCH_LEN];
    Slot prior;
} Panel;
static const char letters[] = " ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789-_.";
#define DONE ((int)sizeof(letters) - 1)
static int cycle(int x, int count) { return (x % count + count) % count; }
static void report(Panel *p, const char *msg) { snprintf(p->status, sizeof p->status, "%s", msg); }
static int current_id(wrap_t *w) {
    char buf[16];
    eng_get(w, "cart_user", buf, sizeof buf);
    int u = atoi(buf);
    return u > 0 && u <= CART_SIZE && shelf.slots[u - 1].name[0] ? CART_COUNT + u - 1 : get_program(w);
}
static void mark_user(wrap_t *w, int u) {
    char s[16];
    snprintf(s, sizeof s, "%d", u);
    eng_set(w, "cart_user", s);
}
static int present(int id) { return id < CART_COUNT || shelf.slots[id - CART_COUNT].name[0]; }
static const char *patch_name(int id) {
    return id < CART_COUNT ? titles[id] + 5 : shelf.slots[id - CART_COUNT].name;
}
static void load_id(wrap_t *w, int id) {
    if (id < CART_COUNT) {
        char buf[16];
        snprintf(buf, sizeof buf, "%d", id);
        eng_set(w, PARAMS[PROG_PARAM].key, buf);
    } else {
        eng_set(w, "state", shelf.slots[id - CART_COUNT].patch);
        mark_user(w, id - CART_COUNT + 1);
    }
    for (int i = 0; i < NPARAMS; i++)
        w->changed[i] = 1;
}
static void send_job(Panel *p, Job j) {
    Writer *r = &p->writer;
    p->mode = HOME;
    p->reset = 1;
    if (!r->started) {
        report(p, "Storage unavailable");
        return;
    }
    pthread_mutex_lock(&r->lock);
    p->busy = 1;
    r->job = j;
    r->queued = 1;
    r->done = 0;
    pthread_cond_signal(&r->wake);
    pthread_mutex_unlock(&r->lock);
    report(p, j.op == SCAN ? "Reading library..." : "Saving...");
}
static void finish_job(wrap_t *w) {
    Panel *p = w->cart;
    Writer *r = &p->writer;
    if (!p->busy)
        return;
    pthread_mutex_lock(&r->lock);
    if (r->done) {
        Job *j = &r->job;
        p->busy = 0;
        p->reset = 1;
        if (!r->ok)
            report(p, j->op == SCAN ? "Card unavailable" : "Write failed or slot changed");
        else if (j->op == SCAN)
            report(p, shelf.invalid ? "Invalid slots skipped" : "");
        else if (j->op == STAR)
            report(p, j->on ? "Added to favorites" : "Removed from favorites");
        else if (j->op == DELETE) {
            mark_user(w, 0);
            report(p, "Deleted / sound still playing");
        } else {
            char now[PATCH_LEN];
            eng_get(w, "patch", now, sizeof now);
            if (j->op != RENAME && !strcmp(now, j->after.patch))
                mark_user(w, j->id - CART_COUNT + 1);
            snprintf(p->status, sizeof p->status, "%s U%03d", j->op == RENAME ? "Renamed" : "Saved",
                     j->id - CART_COUNT + 1);
        }
    }
    pthread_mutex_unlock(&r->lock);
}
static void set_star(Panel *p, int id, int on) {
    if (shelf.stars[id] != on)
        send_job(p, (Job){.op = STAR, .id = id, .on = on});
}
static void pick_letter(Panel *p) {
    const char *s = strchr(letters, p->name[p->cursor]);
    p->letter = s ? (int)(s - letters) : 0;
}
static void start_action(wrap_t *w, int id) {
    Panel *p = w->cart;
    p->action = p->row;
    p->source = id;
    p->mode = HOME;
    p->reset = 1;
    if (p->row == CANCEL)
        return;
    if (p->row == FAVORITE) {
        set_star(p, id, !shelf.stars[id]);
        return;
    }
    p->slot = id - CART_COUNT;
    if (p->row == SAVE_AS) {
        for (p->slot = 0; p->slot < CART_SIZE; p->slot++) {
            Slot *s = shelf.slots + p->slot;
            if (!s->bad && !s->name[0])
                break;
        }
        if (p->slot == CART_SIZE) {
            report(p, "User bank full");
            return;
        }
    } else if (p->slot < 0 && p->row != REVERT) {
        report(p, "Factory / use Save As New");
        return;
    }
    if (p->slot >= 0)
        p->prior = shelf.slots[p->slot];
    eng_get(w, "patch", p->original, sizeof p->original);
    p->mode = CONFIRM;
    p->yes = 0;
    if (p->row == SAVE_AS || p->row == RENAME_ITEM) {
        p->mode = NAME;
        p->cursor = 0;
        snprintf(p->name, sizeof p->name, "%-12.12s", patch_name(id));
        pick_letter(p);
        // Turn once to edit the first character, or accept the whole suggested name.
        p->letter = DONE;
    }
}
static void confirm_action(wrap_t *w, int id) {
    Panel *p = w->cart;
    p->mode = HOME;
    p->reset = 1;
    if (!p->yes)
        return;
    if (id != p->source) {
        report(p, "Patch changed / cancelled");
        return;
    }
    // The synth may have received MIDI/automation while the confirmation was open.
    char live[PATCH_LEN];
    eng_get(w, "patch", live, sizeof live);
    if ((p->action == SAVE_AS || p->action == REPLACE || p->action == REVERT) &&
        strcmp(live, p->original)) {
        report(p, "Edits changed / try again");
        return;
    }
    if (p->action == REVERT) {
        load_id(w, id);
        report(p, "Reloaded");
        return;
    }
    Job j = {.id = CART_COUNT + p->slot, .before = p->prior};
    if (p->action == REMOVE)
        j.op = DELETE;
    else {
        j.op = p->action == SAVE_AS ? NEW : p->action == RENAME_ITEM ? RENAME : OVERWRITE;
        strcpy(j.after.name, j.op == OVERWRITE ? p->prior.name : p->name);
        strcpy(j.after.patch, j.op == RENAME ? p->prior.patch : p->original);
    }
    send_job(p, j);
}
static void name_push(Panel *p) {
    if (p->letter == DONE + 1) {
        p->mode = HOME;
        p->reset = 1;
        return;
    }
    if (p->letter < DONE) {
        p->name[p->cursor] = letters[p->letter];
        if (++p->cursor < NAME_LEN) {
            pick_letter(p);
            return;
        }
        p->cursor = NAME_LEN - 1;
    }
    int len = NAME_LEN;
    while (len && p->name[len - 1] == ' ')
        len--;
    if (!len) {
        p->cursor = 0;
        pick_letter(p);
        return;
    }
    p->name[len] = 0;
    p->mode = CONFIRM;
    p->yes = 0;
}
static int favorite_ids(int *list);
static void move_patch(wrap_t *w, int id, int delta, int bank) {
    int target = id;
    if (bank) {
        w->cart->favorites = 0;
        int n = cycle(id / CART_SIZE + delta, TOTAL / CART_SIZE);
        for (int i = 0; i < CART_SIZE; i++)
            if (present(n * CART_SIZE + i)) {
                target = n * CART_SIZE + i;
                break;
            }
        if (target == id && n == CART_COUNT / CART_SIZE && id < CART_COUNT)
            report(w->cart, "No user patches");
    } else {
        int step = delta < 0 ? -1 : 1;
        if (w->cart->favorites) {
            int ids[TOTAL], n = favorite_ids(ids);
            if (n) {
                for (int i = 0; i < abs(delta); i++)
                    do {
                        target = cycle(target + step, TOTAL);
                    } while (!present(target) || !shelf.stars[target]);
                if (target != id)
                    load_id(w, target);
                return;
            }
            w->cart->favorites = 0;
        }
        for (int i = 0; i < abs(delta); i++)
            do {
                target = cycle(target + step, TOTAL);
            } while (!present(target));
    }
    if (target != id)
        load_id(w, target);
}
static bool cart_input(const void *plugin, const sample_screen_input_t *in) {
    wrap_t *w = ((const AEffect *)plugin)->object;
    Panel *p = w->cart;
    if (in->kind > SAMPLE_SCREEN_STEP)
        return false;
    flush_pend0(&w->fx);
    pthread_mutex_lock(&catalog);
    finish_job(w);
    if (!p->busy && !shelf.ready)
        send_job(p, (Job){.op = SCAN});
    else if (!p->busy && shelf.ready) {
        int id = current_id(w), d = in->value % 1024, step = in->kind == SAMPLE_SCREEN_STEP;
        report(p, "");
        if (in->kind == SAMPLE_SCREEN_PUSH) {
            if (p->mode == HOME) {
                p->mode = MENU;
                p->row = 0;
            } else if (p->mode == MENU)
                start_action(w, id);
            else if (p->mode == NAME)
                name_push(p);
            else
                confirm_action(w, id);
        } else if (p->mode == HOME) {
            if (in->shift) {
                p->mode = MENU;
                p->row = 0;
            } else
                move_patch(w, id, d, step);
        } else if (p->mode == MENU)
            p->row = cycle(p->row + d, 7);
        else if (p->mode == NAME) {
            if (in->shift)
                p->letter = DONE;
            else if (step) {
                p->cursor = cycle(p->cursor + d, NAME_LEN);
                pick_letter(p);
            } else
                p->letter = cycle(p->letter + d, DONE + 2);
        } else
            p->yes = d > 0;
    }
    pthread_mutex_unlock(&catalog);
    return true;
}
static int favorite_ids(int *list) {
    int n = 0;
    for (int i = 0; i < TOTAL; i++)
        if (present(i) && shelf.stars[i])
            list[n++] = i;
    return n;
}
static void read_knobs(wrap_t *w, const sample_screen_frame_t *f) {
    Panel *p = w->cart;
    int id = current_id(w);
    int skip = f->redraw_all || p->reset || p->busy || !shelf.ready || p->mode != HOME || f->shift;
    p->reset = 0;
    for (int k = 0; k < 3; k++) {
        int x = f->pots[k], prev = p->pots[k];
        if (skip || x < 0 || prev < 0) {
            p->pots[k] = x;
            continue;
        }
        if (x > 127 || abs(prev - x) < (k == 1 ? 5 : 2))
            continue;
        p->pots[k] = x;
        report(p, "");
        if (k == 1) {
            if ((x >= 88 && x > prev) || (x <= 39 && x < prev))
                set_star(p, id, x >= 88);
        } else {
            int ids[TOTAL], n = 0;
            if (!k) {
                int base = id / CART_SIZE * CART_SIZE;
                for (int i = base; i < base + CART_SIZE; i++)
                    if (present(i))
                        ids[n++] = i;
            } else
                n = favorite_ids(ids);
            p->favorites = k == 2 && n;
            if (!n)
                report(p, "No favorites yet");
            else if (id != ids[x * n / 128])
                load_id(w, ids[x * n / 128]);
        }
        for (int j = 0; j < 3; j++)
            p->pots[j] = f->pots[j];
        break;
    }
}
#include "draw.h"
static void cart_controls(const void *v, uint32_t ids[3]) {
    (void)v;
    for (int k = 0; k < 3; k++)
        ids[k] = SAMPLE_SCREEN_NO_CONTROL;
}
static const sample_screen_t cart_api = {cart_draw, cart_input, cart_controls};
static intptr_t cart_open(wrap_t *w, int call) {
    if (!w->cart) {
        Panel *p = calloc(1, sizeof *p);
        if (!p)
            return 0;
        w->cart = p;
        Writer *r = &p->writer;
        r->host = w;
        r->call = call;
        pthread_mutex_init(&r->lock, NULL);
        pthread_cond_init(&r->wake, NULL);
        r->started = pthread_create(&r->thread, NULL, write_loop, r) == 0;
        send_job(p, (Job){.op = SCAN});
    }
    return (intptr_t)&cart_api;
}
static void cart_close(wrap_t *w) {
    if (!w->cart)
        return;
    Writer *r = &w->cart->writer;
    pthread_mutex_lock(&r->lock);
    r->stop = 1;
    pthread_cond_signal(&r->wake);
    pthread_mutex_unlock(&r->lock);
    if (r->started)
        pthread_join(r->thread, NULL);
    pthread_cond_destroy(&r->wake);
    pthread_mutex_destroy(&r->lock);
    free(w->cart);
}
