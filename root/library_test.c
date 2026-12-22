// SPDX-License-Identifier: AGPL-3.0-only
#define main upstream_checks
#include "mpc/tools/host_test.c"
#undef main
#include "sample_screen.h"
#include <assert.h>
#include <stdatomic.h>
#include <sys/stat.h>
static atomic_int notices;
static intptr_t fake(AEffect *e, int32_t op, int32_t i, intptr_t v, void *p, float o) {
    if (op == 35)
        atomic_fetch_add(&notices, 1);
    return host(e, op, i, v, p, o);
}
static AEffect *a;
static const sample_screen_t *api;
static uint32_t pixels[320 * 218];
static sample_screen_frame_t f = {
    .pixels = pixels, .width = 320, .height = 218, .stride = 320, .pots = {0, 0, 0}};
static void draw(void) { assert(api->draw(a, &f)); }
static void wait_disk(void) {
    for (int i = 0; i < 3000 && !atomic_load(&notices); i++)
        usleep(1000);
    assert(atomic_exchange(&notices, 0) > 0);
    draw();
}
static void open_panel(void) {
    a = VSTPluginMain(fake);
    assert(a && a->d(a, 51, 0, 0, SAMPLE_SCREEN_VST2_CANDO, 0) == 1);
    api = (void *)a->d(a, 50, SAMPLE_SCREEN_VST2, 0, NULL, 0);
    assert(api);
    uint32_t ids[3] = {0};
    api->controls(a, ids);
    assert(ids[0] == SAMPLE_SCREEN_NO_CONTROL);
    wait_disk();
}
static void snap(const char *name) {
    draw();
    FILE *s = fopen(name, "wb");
    assert(s);
    fwrite(pixels, sizeof pixels, 1, s);
    fclose(s);
}
static void event(int kind, int v, int shift) {
    sample_screen_input_t i = {kind, v, shift};
    assert(api->input(a, &i));
    draw();
}
static void push(void) { event(1, 1, 0); }
static void turn(int d) { event(0, d, 0); }
static void menu(int i) {
    event(0, 1, 1);
    if (i)
        turn(i);
    push();
}
static void yes(void) {
    turn(1);
    push();
    wait_disk();
}
static const char *chunk(void) {
    void *s;
    assert(a->d(a, 23, 0, 0, &s, 0) > 10);
    return s;
}
int main(void) {
    char dir[] = "build/shelf-XXXXXX";
    assert(mkdtemp(dir));
    setenv("CART_TEST_ROOT", dir, 1);
    char file[180], star[180];
    snprintf(file, sizeof file, "%s/U001.patch", dir);
    snprintf(star, sizeof star, "%s/027.star", dir);
    char temp[200];
    snprintf(temp, sizeof temp, "%s.tmp", file);
    FILE *leftover = fopen(temp, "w");
    assert(leftover);
    fputs("previous save", leftover);
    fclose(leftover);
    open_panel();
    f.pots[0] = 27;
    draw();
    assert(a->d(a, 3, 0, 0, NULL, 0) == 27);
    f.pots[1] = 110;
    draw();
    wait_disk();
    assert(!access(star, F_OK));
    snap("build/home.raw");
    a->setP(a, 0, .31f);
    a->setP(a, 49, .7f);
    char original[512];
    strcpy(original, chunk());
    event(0, 1, 1);
    snap("build/menu.raw");
    push();
    snap("build/name.raw");
    push();
    snap("build/confirm.raw");
    yes();
    assert(!access(file, F_OK) && strstr(chunk(), " U1"));
    leftover = fopen(temp, "r");
    assert(leftover && fgetc(leftover) == 'p');
    fclose(leftover);
    unlink(temp);
    char user[512];
    strcpy(user, chunk());
    assert(!strncmp(original, user, strlen(original)));
    snap("build/saved.raw");
    a->d(a, 1, 0, 0, NULL, 0);
    open_panel();
    f.pots[2] = 80;
    draw();
    assert(a->d(a, 3, 0, 0, NULL, 0) == 27);
    turn(2);
    assert(a->d(a, 3, 0, 0, NULL, 0) == 27);
    event(2, 1, 0);
    event(2, 1, 0);
    assert(!strcmp(chunk(), user));
    menu(1);
    a->setP(a, 0, .73f);
    turn(1);
    push();
    menu(4);
    turn(1);
    push();
    assert(!strcmp(chunk(), user));
    a->setP(a, 0, .95f);
    menu(1);
    push();
    menu(4);
    turn(1);
    push();
    assert(!strcmp(chunk(), user));
    a->setP(a, 0, .88f);
    menu(1);
    yes();
    assert(strcmp(chunk(), user));
    menu(2);
    turn(3);
    push();
    event(2, -1, 0);
    turn(-3);
    push();
    yes();
    FILE *in = fopen(file, "r");
    assert(in && fgetc(in) == 'A');
    fclose(in);
    menu(3);
    wait_disk();
    menu(5);
    push();
    assert(!access(file, F_OK));
    menu(5);
    yes();
    assert(access(file, F_OK));
    a->d(a, 24, 0, strlen(user) + 1, user, 0);
    assert(!strcmp(chunk(), user));
    a->d(a, 24, 0, strlen(original) + 1, original, 0);
    assert(!strcmp(chunk(), original));
    f.pots[1] = 15;
    draw();
    wait_disk();
    assert(access(star, F_OK));
    a->d(a, 1, 0, 0, NULL, 0);
    // A damaged or foreign file must never be treated as an empty slot.
    FILE *bad = fopen(file, "w");
    assert(bad);
    fputs("invalid", bad);
    fclose(bad);
    open_panel();
    menu(0);
    push();
    yes();
    assert(strstr(chunk(), " U2"));
    menu(5);
    yes();
    a->d(a, 1, 0, 0, NULL, 0);
    in = fopen(file, "r");
    assert(in && fgetc(in) == 'i');
    fclose(in);
    unlink(file);
    // Another writer claims the proposed slot before confirmation.
    open_panel();
    menu(0);
    push();
    FILE *other = fopen(file, "w");
    assert(other);
    fprintf(other, "Other track\n%s\n", original);
    fclose(other);
    yes();
    assert(!strstr(chunk(), " U1"));
    a->d(a, 1, 0, 0, NULL, 0);
    in = fopen(file, "r");
    assert(in && fgetc(in) == 'O');
    fclose(in);
    unlink(file);
    assert(!rmdir(dir));
    puts("Library tests passed: knobs, stars, save, reload, rename, cancel, overwrite, revert, delete, "
         "project recall");
}
