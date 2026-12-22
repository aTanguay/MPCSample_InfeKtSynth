// SPDX-License-Identifier: AGPL-3.0-only
#include "plugin_dir.h"
#include <errno.h>
#include <sys/stat.h>
#include <unistd.h>
#define TOTAL (CART_COUNT + CART_SIZE)
#define NAME_LEN 12
#define PATCH_LEN 512
typedef struct {
    char name[NAME_LEN + 1], patch[PATCH_LEN];
    int bad;
} Slot;
typedef struct {
    Slot slots[CART_SIZE];
    unsigned char stars[TOTAL];
    int ready, invalid;
} Shelf;
enum { SCAN, STAR, NEW, OVERWRITE, RENAME, DELETE };
typedef struct {
    int op, id, on;
    Slot before, after;
} Job;
// A single catalog per loaded plugin. Never perform disk I/O holding the catalog or the audio lock.
static Shelf shelf;
static pthread_mutex_t catalog = PTHREAD_MUTEX_INITIALIZER, disk = PTHREAD_MUTEX_INITIALIZER;
typedef struct {
    pthread_t thread;
    pthread_mutex_t lock;
    pthread_cond_t wake;
    int stop, queued, done, ok, started, call;
    Job job;
    wrap_t *host;
} Writer;
static int cart_dir(char *dir, size_t n) {
#ifdef CART_TEST
    const char *path = getenv("CART_TEST_ROOT");
    if (!path || snprintf(dir, n, "%s", path) >= (int)n)
        return 0;
#else
    char path[512];
    if (!mpc_plugin_dir(path, sizeof path) ||
        snprintf(dir, n, "%s/../../%s", path, CART_FOLDER) >= (int)n)
        return 0;
#endif
    if (mkdir(dir, 0755) == 0)
        return 1;
    struct stat info;
    return errno == EEXIST && stat(dir, &info) == 0 && S_ISDIR(info.st_mode);
}
static void slot_path(char *dst, const char *dir, int i) {
    snprintf(dst, 768, "%s/U%03d.patch", dir, i + 1);
}
static int read_slot(const char *path, Slot *s) {
    memset(s, 0, sizeof *s);
    FILE *f = fopen(path, "rb");
    if (!f) {
        s->bad = errno != ENOENT;
        return !s->bad;
    }
    char raw[600];
    size_t n = fread(raw, 1, sizeof raw - 1, f);
    int ok = feof(f) && !ferror(f) && !memchr(raw, 0, n);
    fclose(f);
    raw[n] = 0;
    char *sep = strchr(raw, '\n');
    s->bad = 1;
    if (!ok || !sep || sep == raw || sep > raw + NAME_LEN)
        return 0;
    *sep++ = 0;
    for (char *p = raw; *p; p++)
        if (*p < 32 || *p > 126)
            return 0;
    if (n && raw[n - 1] == '\n')
        raw[n - 1] = 0;
    int values[N], user;
    if (strlen(sep) >= PATCH_LEN || !cart_parse(sep, values, &user) || user)
        return 0;
    strcpy(s->name, raw);
    strcpy(s->patch, sep);
    s->bad = 0;
    return 1;
}
static int atomic_file(const char *path, const char *text) {
    char temp[800];
    // Keep abandoned temporary files intact after an interrupted write.
    snprintf(temp, sizeof temp, "%s.XXXXXX", path);
    int fd = mkstemp(temp);
    if (fd < 0)
        return 0;
    FILE *f = fdopen(fd, "wb");
    if (!f) {
        close(fd);
        unlink(temp);
        return 0;
    }
    int ok = fputs(text, f) >= 0 && fflush(f) == 0 && fsync(fileno(f)) == 0;
    if (fclose(f))
        ok = 0;
    if (ok && rename(temp, path) == 0)
        return 1;
    unlink(temp);
    return 0;
}
static int execute_job(Job *j) {
    char dir[700], path[768], text[600];
    if (!cart_dir(dir, sizeof dir))
        return 0;
    if (j->op == SCAN) {
        Shelf *s = calloc(1, sizeof *s);
        if (!s)
            return 0;
        for (int i = 0; i < CART_SIZE; i++) {
            slot_path(path, dir, i);
            if (!read_slot(path, s->slots + i))
                s->invalid++;
        }
        for (int i = 0; i < TOTAL; i++) {
            snprintf(path, sizeof path, "%s/%03d.star", dir, i);
            s->stars[i] = access(path, F_OK) == 0;
        }
        s->ready = 1;
        pthread_mutex_lock(&catalog);
        shelf = *s;
        pthread_mutex_unlock(&catalog);
        free(s);
        return 1;
    }
    if (j->id < 0 || j->id >= TOTAL)
        return 0;
    if (j->op == STAR) {
        snprintf(path, sizeof path, "%s/%03d.star", dir, j->id);
        if (j->on ? !atomic_file(path, "1\n") : (unlink(path) && errno != ENOENT))
            return 0;
        pthread_mutex_lock(&catalog);
        shelf.stars[j->id] = j->on;
        pthread_mutex_unlock(&catalog);
        return 1;
    }
    int i = j->id - CART_COUNT;
    if (i < 0)
        return 0;
    Slot old;
    slot_path(path, dir, i);
    if (!read_slot(path, &old) || strcmp(old.patch, j->before.patch) ||
        strcmp(old.name, j->before.name))
        return 0;
    if (j->op == DELETE) {
        if (!old.name[0] || unlink(path))
            return 0;
        snprintf(path, sizeof path, "%s/%03d.star", dir, j->id);
        unlink(path);
    } else {
        if ((j->op == NEW) == !!old.name[0])
            return 0;
        snprintf(text, sizeof text, "%s\n%s\n", j->after.name, j->after.patch);
        if (!atomic_file(path, text))
            return 0;
    }
    pthread_mutex_lock(&catalog);
    shelf.slots[i] = j->after;
    if (j->op == DELETE)
        shelf.stars[j->id] = 0;
    pthread_mutex_unlock(&catalog);
    return 1;
}
static void *write_loop(void *v) {
    Writer *r = v;
    pthread_mutex_lock(&r->lock);
    for (;;) {
        while (!r->queued && !r->stop)
            pthread_cond_wait(&r->wake, &r->lock);
        if (!r->queued)
            break;
        Job j = r->job;
        r->queued = 0;
        pthread_mutex_unlock(&r->lock);
        pthread_mutex_lock(&disk);
        int ok = execute_job(&j);
        pthread_mutex_unlock(&disk);
        pthread_mutex_lock(&r->lock);
        r->ok = ok;
        r->done = 1;
        pthread_mutex_unlock(&r->lock);
        wrap_t *w = r->host;
        if (w->master)
            w->master(&w->fx, 35, r->call, 0, NULL, 0);
        pthread_mutex_lock(&r->lock);
    }
    pthread_mutex_unlock(&r->lock);
    return NULL;
}
