/* Buddy with its collection: fidget.c as it is, plus the Buddy collection pages (buddy-collection.h).
 * fidget.c is included whole and its own main stays beside ours, unused; the menu's sixth row, the pages, and
 * a loop that hands input and drawing to them first are all that is new here. build.sh compiles this file.
 * Built with -DHOST it is fidget.c's preview and check, unchanged: the pages are for the Q2 itself. */
#define main fidget_main
#include "fidget.c"
#undef main

#ifdef HOST
int main(int argc, char **argv) { return fidget_main(argc, argv); }
#else
#include "buddy-collection.h"

static buddy app;

int main(int argc, char **argv) {
    unsigned var[40], fix[17];
    int fb = (int)sc(SYS_open, (long)"/dev/fb0", O_RDWR | O_CLOEXEC, 0, 0, 0, 0);
    if (fb < 0 || sc(SYS_ioctl, fb, FBIOGET_VSCREENINFO, (long)var, 0, 0, 0) ||
        sc(SYS_ioctl, fb, FBIOGET_FSCREENINFO, (long)fix, 0, 0, 0))
        return 1;
    unsigned line = fix[11] / 4, y0 = var[5], back = y0 ? 0 : W; /* demo's other page */
    /* the Q2's panel only: 320 x 375 portrait, 32 bpp, red at 16, two pages */
    if (var[0] != H || var[1] != W || var[3] < 2 * W || var[6] != 32 || var[8] != 16 || line < H ||
        2 * W * line * 4 > fix[5])
        return 1;
    unsigned *mem = (unsigned *)sc(SYS_mmap, 0, (long)fix[5], 3, 1, fb, 0); /* RW, MAP_SHARED */
    if ((long)mem < 0 && (long)mem > -4096) return 1;

    struct { unsigned short family; char path[108]; } addr = { 1, INPUT_SOCK }; /* AF_UNIX */
    int sock = (int)sc(SYS_socket, 1, 1, 0, 0, 0, 0); /* SOCK_DGRAM, MIPS numbering */
    sc(SYS_unlink, (long)INPUT_SOCK, 0, 0, 0, 0, 0);
    if (sock >= 0) sc(SYS_bind, sock, (long)&addr, sizeof addr, 0, 0, 0);

    rng ^= (unsigned)now_ms();
    for (char **e = argv + argc + 1; *e; ++e) { /* the environment, after argv's NULL */
        const char *v = *e, *k = "Q2_POPUP=";
        while (*k && *v == *k) ++v, ++k;
        if (!*k) pop_read(v);
    }
    paths(argc > 0 ? argv[0] : "");
    coll_paths();
    init(&app, 0);
    app.now = now_s();
    load(&app);
    coll_load();
    coll_minimal_accent();
    int pal = app.pal, on_pet = app.on_pet, buddy_choice = app.buddy_choice;
    long long last = now_ms(), acc = 0, next = last, saved = last;
    while (!app.quit) {
        long long t = now_ms();
        app.now = now_s();
        int wait = next > t ? (int)(next - t) : 0;
        struct { int fd; short events, revents; } p = { sock, 1, 0 };
        sc(SYS_poll, (long)&p, sock >= 0, wait, 0, 0, 0);
        char msg[64];
        for (long n; sock >= 0 && (n = sc(SYS_recv, sock, (long)msg, sizeof msg - 1, MSG_DONTWAIT, 0, 0)) > 0;)
            msg[n] = 0, coll_input(&app, msg);
        t = now_ms();
        if (t < next) continue;
        acc += t - last, last = t;
        if (acc > 100) acc = 100; /* after a stall, no catching up in one go */
        for (; acc >= 8; acc -= 8) step(&app, 0.008f), coll_step(0.008f);
        update_shown(&app); /* which pet shows, once a frame, before drawing */
        coll_render(&app, canvas);
        /* turned clockwise onto the portrait panel: view (x, y) is panel (H-1-y, x) */
        unsigned *page = mem + back * line;
        for (int py = 0; py < W; ++py) {
            unsigned *row = page + py * line;
            const unsigned *src = canvas + (H - 1) * W + py;
            for (int px = 0; px < H; ++px, src -= W) row[px] = *src;
        }
        var[5] = back;
        sc(SYS_ioctl, fb, FBIOPAN_DISPLAY, (long)var, 0, 0, 0);
        back = back ? 0 : W;
        next = t + (coll_lively(&app) ? 16 : 33);
        /* now: a held Return's TERM saves nothing */
        if (app.pal != pal || app.on_pet != on_pet || app.buddy_choice != buddy_choice)
            pal = app.pal, on_pet = app.on_pet, buddy_choice = app.buddy_choice, save_state(&app);
        if (cl.dirty) cl.dirty = 0, coll_save();
        if (app.save || (app.on_pet && t - saved > 5 * 60 * 1000)) app.save = 0, saved = t, save_pet(&app.tm);
    }
    if (app.tm.magic == TAMA_MAGIC) save_pet(&app.tm);
    if (var[5] != y0) var[5] = y0, sc(SYS_ioctl, fb, FBIOPAN_DISPLAY, (long)var, 0, 0, 0);
    sc(SYS_unlink, (long)INPUT_SOCK, 0, 0, 0, 0, 0);
    return 0;
}
#endif
