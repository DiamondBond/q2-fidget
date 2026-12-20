/* Buddy Sets (q2-fidget): a menu row under Pet that opens full-screen pages, in the look of Q2 Pod's own
 * settings lists, to pick one of the collection's buddies and, if wanted, give the Q2 its boot-logo and lock
 * screen and Buddy Theme. Included by buddy-collection.c after fidget.c, whose statics it uses; device build only.
 *
 * On the card (the .fidget folder's collection/ comes from this repo's collection/, see build.sh):
 *   .fidget/collection/buddies/NAME.png       the 1344 x 384 sheet, copied to .fidget/buddy.png (a file of your own
 *                                             there first becomes buddy-own.png, a boot logo of yours boot-logo-own.jpg)
 *   .fidget/collection/previews/NAME.png      what the gallery shows
 *   .fidget/collection/boot-logos/NAME.jpg    copied to Q2Pod/boot/boot-logo.jpg
 *   .fidget/collection/lock-screens/NAME.jpg  copied to lockscreenimage/buddy-lockscreen.jpg
 *   .fidget/collection/buddy-theme/NAME.txt   copied to Q2Pod/themes/buddy-theme/theme.txt
 *   .fidget/collection/images/NAME.jpg        copied to Q2Pod/images/art01.jpg
 *   .fidget/collection/Poop.png, Meal.png, Snack.png  the pet's poop and food, Buddy Sets on and Pet: Custom
 *   .fidget/collection.cfg                    the switches and the pick, 5 bytes
 * On newer firmware .q2/apps/fidget/ holds the same files and .q2/ replaces Q2Pod/. */

#define NBUD 9
static const char *const bud_names[NBUD] = { "Alien", "Bear", "Blossom", "Capy", "Dino", "Kitten", "Lion", "Robot", "Tiger" }; /* shown, and the files' names */

/* The notes, as the zip's IMPORTANT.txt files have them */
static const char *const note_title[3] = { "Read Me", "Read Me", "Read Me" };
static const char *const note_text[3] = {
    "Buddy boot logos only have dark mode.\n\n"
    "If Q2 is set to light mode or automatic, it will still display the dark variant of the boot logo with "
    "the selected buddy overlaid.",
    "For the best experience some settings need to be manually changed in Settings > System > Display > "
    "Lock Screen.\n\n"
    "- Lock Screen: Set to ON\n- Show Time: Set to OFF\n- Layout: Default\n\n"
    "For the initial set up, it's required to go to Settings > System > Display > Lock Screen, scroll down to "
    "Custom Lock Screen and manually select the new Buddy wallpaper to activate it. Subsequent Buddy changes "
    "will overwrite the same file, so it automatically changes with the Buddies.\n\n"
    "Only 5 custom lock screens are allowed. If 5 are already in the lockscreenimage folder, remove one "
    "first: Buddy never deletes your files, and skips the lock screen until there is room.",
    "Buddy Themes are built over the Minimal theme base. They add a splash of color, rename the home menu rows "
    "with quirky names based on the Buddy personality, and show a buddy image alternating with Album Art every "
    "8 seconds.\n\n"
    "To activate a Buddy Theme, go to Settings > System > Display > Appearance > Theme, scroll down to "
    "Buddy Theme and manually select it.\n\n"
    "When changing Buddy later, select a different theme first, then reapply Buddy Theme.",
};

enum { PG_NONE, PG_MAIN, PG_TEXT, PG_GALLERY };
enum { R_MASTER, R_SELECT, R_BOOT, R_BOOTINFO, R_LOCK, R_LOCKINFO, R_THEME, R_THEMEINFO, PG_ROWS };
static const char *const row_label[PG_ROWS] = { "Buddy Sets", "Select Buddy", "Set Boot Logo", "Read Me", "Set Lock Screen", "Read Me", "Set Theme", "Read Me" };
static const int row_switch[PG_ROWS] = { 1, 0, 1, 0, 1, 0, 1, 0 }; /* a switch, else a row with an arrow */

#define MENU6_ROWS 6 /* Continue, Colour, Tamagotchi, Pet, Buddy Sets, Quit */
#define PG_HEAD 36   /* the title's strip, then PG_ROWS rows of PG_ROW: 316 of the 320 */
#define PG_ROW 35
#define PG_X 50      /* clear of the glass's rounded corners */
#define LINE_H (FONT_H + 6)
#define THUMB 84     /* a preview, drawn this square, in a cell of CELL_G */
#define CELL_G 92
#define GX ((W - 3 * CELL_G) / 2)
#define COPY_CHUNK 16384
#define LOCK_MAX 5   /* the Q2 takes 5 custom lock screens */

static struct {
    int page, sel, down;            /* the page, its row, the row a touch went down on, plus 1 */
    int note, scroll, ty, sc0, moved; /* the text page: which, its first line, a drag */
    int gsel, gdown;                /* the gallery's pick, the cell a touch went down on, plus 1 */
    int has_accent;                 /* Minimal's accent, read from the Q2's config */
    col accent_env;
    float wheel, toast_t;
    int on, boot, lock, cur, theme, dirty; /* the switches, the buddy applied (-1 none), settings to keep */
    char toast[64], fdir[200], sdroot[200], pod[210];
} cl = { .cur = -1 };

/* ---- the card ---- */

#define SYS_mkdir 4039
#define SYS_stat64 4213
#define SYS_getdents64 4219
#define SYS_fsync 4118
#define O_DIRECTORY_ 0x10000

static char *pj(char *out, const char *a, const char *b, const char *c, const char *d) { /* four pieces, one path */
    char *e = put(out, a);
    e = put(e, b), e = put(e, c);
    put(e, d);
    return out;
}
static int same(const char *a, const char *b) {
    while (*a && *a == *b) ++a, ++b;
    return *a == *b;
}
static void fs_mkdir(const char *path) { /* an existing folder is fine */
    char p[220];
    char *e = put(p, path);
    if (e > p && e[-1] == '/') e[-1] = 0;
    sc(SYS_mkdir, (long)p, 0755, 0, 0, 0, 0);
}
static long fs_read_all(const char *path, unsigned char *buf, long max) { /* its bytes, -1 if it won't open */
    long fd = sc(SYS_open, (long)path, O_CLOEXEC, 0, 0, 0, 0), n = 0, k;
    if (fd < 0) return -1;
    while (n < max && (k = sc(SYS_read, fd, (long)(buf + n), max - n, 0, 0, 0)) > 0) n += k;
    sc(SYS_close, fd, 0, 0, 0, 0, 0);
    return n;
}
static unsigned char copybuf[COPY_CHUNK];
/* src to dst, whole or not at all (written beside it, then renamed over): 0, 1 no src, 2 couldn't write */
static int fs_copy(const char *src, const char *dst) {
    char tmp[230];
    pj(tmp, dst, ".tmp", "", "");
    long in = sc(SYS_open, (long)src, O_CLOEXEC, 0, 0, 0, 0);
    if (in < 0) return 1;
    long out = sc(SYS_open, (long)tmp, O_WRONLY | O_CREAT | O_TRUNC | O_CLOEXEC, 0644, 0, 0, 0), total = 0, k = 0;
    int bad = out < 0;
    while (!bad && (k = sc(SYS_read, in, (long)copybuf, COPY_CHUNK, 0, 0, 0)) > 0) {
        for (long done = 0, w; done < k && !bad; done += w) {
            w = sc(SYS_write, out, (long)(copybuf + done), k - done, 0, 0, 0);
            if (w <= 0) bad = 1, w = 0;
        }
        total += k;
    }
    sc(SYS_close, in, 0, 0, 0, 0, 0);
    if (out >= 0 && !bad && sc(SYS_fsync, out, 0, 0, 0, 0, 0)) bad = 1;
    if (out >= 0) sc(SYS_close, out, 0, 0, 0, 0, 0);
    if (bad || k < 0 || !total || sc(SYS_rename, (long)tmp, (long)dst, 0, 0, 0, 0)) {
        if (out >= 0) sc(SYS_unlink, (long)tmp, 0, 0, 0, 0, 0);
        return 2;
    }
    return 0;
}

/* A file's size, -1 if there is none. ponytail: stat64's layout, st_size at byte 56, is MIPS o32's */
static long fs_size(const char *path) {
    unsigned st[32];
    return sc(SYS_stat64, (long)path, (long)st, 0, 0, 0, 0) ? -1 : (long)st[14];
}
/* Before dst first goes to ours, a file of the user's there becomes own (renamed, so nothing is lost), unless own
 * exists or the file is ours: the size of one of the collection's nine (dir, ext). ponytail: a file of the user's
 * with exactly one of those sizes reads as ours; a checksum would tell, if it ever matters */
static int keep_own(const char *dst, const char *own, const char *dir, const char *ext) { /* 1: couldn't, so don't write */
    char s[230];
    long n = fs_size(dst);
    if (n < 0 || fs_size(own) >= 0) return 0;
    for (int i = 0; i < NBUD; ++i)
        if (fs_size(pj(s, cl.fdir, dir, bud_names[i], ext)) == n) return 0;
    return sc(SYS_rename, (long)dst, (long)own, 0, 0, 0, 0) != 0;
}
/* The files in dir that aren't ours (buddy-lockscreen.jpg): folders, sidecars (._*) and . .. left out */
static int lock_others(const char *dir) {
    int n = 0;
    long fd = sc(SYS_open, (long)dir, O_CLOEXEC | O_DIRECTORY_, 0, 0, 0, 0);
    if (fd < 0) return 0;
    for (long k; (k = sc(SYS_getdents64, fd, (long)copybuf, COPY_CHUNK, 0, 0, 0)) > 0;)
        for (long o = 0; o + 20 <= k;) {
            const unsigned char *d = copybuf + o;
            const char *nm = (const char *)d + 19;
            unsigned reclen = (unsigned)(d[16] | d[17] << 8);
            if (reclen < 20) break;
            o += reclen;
            n += d[18] != 4 && nm[0] != '.' && !same(nm, "buddy-lockscreen.jpg.tmp"); /* a copy a power cut left */
        }
    sc(SYS_close, fd, 0, 0, 0, 0, 0);
    return n;
}

/* ---- what's kept, and where ---- */

static void coll_paths(void) {
    char *e = put(cl.fdir, state_path);
    while (e > cl.fdir && e[-1] != '/') --e;
    *e = 0;
    char *s = put(cl.sdroot, cl.fdir);
    static const char nested[] = ".q2/apps/fidget/";
    int moved = s - cl.sdroot >= (int)sizeof nested - 1 && same(s - (sizeof nested - 1), nested);
    if (moved) s -= sizeof nested - 1;
    else {
        if (s > cl.sdroot) --s;
        while (s > cl.sdroot && s[-1] != '/') --s;
    }
    *s = 0;
    if (!cl.sdroot[0]) put(cl.sdroot, "/mnt/mmc/");
    put(put(cl.pod, cl.sdroot), moved ? ".q2" : "Q2Pod");
}
static void coll_load(void) {
    char p[220], c[5] = { 0, 0, 0, 0, 0 };
    long n = fs_read_all(pj(p, cl.fdir, "collection.cfg", "", ""), (unsigned char *)c, 5);
    if (n < 4) return;
    cl.on = c[0] == '1', cl.boot = c[1] == '1', cl.lock = c[2] == '1';
    cl.cur = c[3] >= '0' && c[3] < '0' + NBUD ? c[3] - '0' : -1;
    cl.theme = n >= 5 && c[4] == '1'; /* existing four-byte settings remain valid */
}
static void coll_save(void) {
    char p[220], c[5] = { (char)('0' + cl.on), (char)('0' + cl.boot), (char)('0' + cl.lock), cl.cur >= 0 ? (char)('0' + cl.cur) : '-', (char)('0' + cl.theme) };
    long fd = sc(SYS_open, (long)pj(p, cl.fdir, "collection.cfg", "", ""), O_WRONLY | O_CREAT | O_TRUNC | O_CLOEXEC, 0644, 0, 0, 0);
    if (fd >= 0) sc(SYS_write, fd, (long)c, 5, 0, 0, 0), sc(SYS_close, fd, 0, 0, 0, 0, 0);
}

/* ---- applying a buddy ---- */

static void toast(const char *s) {
    put(cl.toast, s);
    cl.toast_t = 2.4f;
}
#define A_SHEET 1
#define A_BOOT 2
#define A_LOCK 4
#define A_THEME 8
/* Buddy i's sheet as buddy.png (and shown now), its boot-logo, its lock screen and its theme with its home picture,
 * as parts say.
 * Whether the sheet part, if asked, was copied */
static int coll_apply(buddy *b, int i, int parts) {
    char s[230], d[230], o[230];
    int miss = 0, fail = 0, full = 0, ok = 1, r;
    if (parts & A_SHEET) {
        fs_mkdir(cl.fdir);
        r = keep_own(sheet_path, pj(o, cl.fdir, "buddy-own.png", "", ""), "collection/buddies/", ".png") ? 2 :
            fs_copy(pj(s, cl.fdir, "collection/buddies/", bud_names[i], ".png"), sheet_path);
        miss += r == 1, fail += r == 2, ok = !r;
        if (!r) { /* Pet becomes Custom, and the sheet is read again */
            b->buddy_choice = CHOICE_CUSTOM;
            if (b->showing == CHOICE_CUSTOM) load_shown_sheet(b);
            else update_shown(b);
        }
    }
    if (parts & A_BOOT) {
        fs_mkdir(cl.pod);
        fs_mkdir(pj(d, cl.pod, "/boot", "", ""));
        pj(d, cl.pod, "/boot/boot-logo.jpg", "", "");
        r = keep_own(d, pj(o, cl.pod, "/boot/boot-logo-own.jpg", "", ""), "collection/boot-logos/", ".jpg") ? 2 :
            fs_copy(pj(s, cl.fdir, "collection/boot-logos/", bud_names[i], ".jpg"), d);
        miss += r == 1, fail += r == 2;
    }
    if (parts & A_LOCK) {
        fs_mkdir(pj(d, cl.sdroot, "lockscreenimage", "", ""));
        if (fs_size(pj(o, cl.sdroot, "lockscreenimage/buddy-lockscreen.jpg", "", "")) < 0 &&
            lock_others(pj(d, cl.sdroot, "lockscreenimage/", "", "")) >= LOCK_MAX)
            full = 1; /* the Q2 takes 5, and none of the user's goes */
        else {
            r = fs_copy(pj(s, cl.fdir, "collection/lock-screens/", bud_names[i], ".jpg"), o);
            miss += r == 1, fail += r == 2;
        }
    }
    if (parts & A_THEME) {
        char theme_file[230], image_file[230];
        fs_mkdir(cl.pod);
        fs_mkdir(pj(d, cl.pod, "/themes", "", ""));
        fs_mkdir(pj(d, cl.pod, "/themes/buddy-theme", "", ""));
        fs_mkdir(pj(d, cl.pod, "/images", "", ""));
        pj(theme_file, cl.pod, "/themes/buddy-theme/theme.txt", "", "");
        r = fs_copy(pj(s, cl.fdir, "collection/buddy-theme/", bud_names[i], ".txt"), theme_file);
        miss += r == 1, fail += r == 2;
        pj(image_file, cl.pod, "/images/art01.jpg", "", "");
        r = keep_own(image_file, pj(o, cl.pod, "/images/art01-own.jpg", "", ""), "collection/images/", ".jpg") ? 2 :
            fs_copy(pj(s, cl.fdir, "collection/images/", bud_names[i], ".jpg"), image_file);
        miss += r == 1, fail += r == 2;
    }
    if (miss) toast("File missing");
    else if (fail) toast("Can't write to the card");
    else if (full) toast("Lock screens are full: remove one");
    else if (parts == A_LOCK || parts == A_THEME) { /* the Q2 still has to be told to use the wallpaper or theme */
        toast(parts == A_LOCK ? "Pick it in Lock Screen settings" : "Pick it in Theme settings");
        cl.toast_t = 6.0f;
    } else {
        put(put(cl.toast, "Applied: "), bud_names[i]);
        cl.toast_t = 2.4f;
    }
    return ok;
}
static void coll_toggle(buddy *b, int row) {
    int *f = row == R_MASTER ? &cl.on : row == R_BOOT ? &cl.boot : row == R_LOCK ? &cl.lock : &cl.theme;
    *f = !*f, cl.dirty = 1;
    if (!*f) return;
    if (!cl.on) return toast("Turn on Buddy Sets");
    if (cl.cur < 0) return toast("Pick a buddy first");
    coll_apply(b, cl.cur, row == R_MASTER ? A_SHEET | (cl.boot ? A_BOOT : 0) | (cl.lock ? A_LOCK : 0) | (cl.theme ? A_THEME : 0) : row == R_BOOT ? A_BOOT : row == R_LOCK ? A_LOCK : A_THEME);
}

/* ---- images: PNGs of RGB, RGBA, grey or indexed (8 bits, or 1 to 8 for grey and indexed), up to 512 px ---- */

#define IMG_MAX 512
static unsigned img_px[IMG_MAX * IMG_MAX]; /* the last one decoded, premultiplied */
static int img_w, img_h;
static const char *png_decode(const char *path) {
    static const unsigned char sig[8] = { 137, 'P', 'N', 'G', 13, 10, 26, 10 };
    const char *bad = "image is damaged";
    long n = fs_read_all(path, sheet_file, SHEET_MAX);
    if (n < 0) return "image is missing";
    if (n >= SHEET_MAX) return "image is too big";
    for (int i = 0; i < 8; ++i)
        if (n < 8 || sheet_file[i] != sig[i]) return "image isn't a PNG";
    unsigned char *p = sheet_file + 8, *e = sheet_file + n, *z = sheet_file;
    unsigned pal[256] = { 0 };
    int w = 0, h = 0, type = -1, depth = 8, ch = 1, npal = 0;
    for (;;) {
        if (e - p < 12 || be32(p) > (unsigned)(e - p - 12)) return bad;
        unsigned len = be32(p);
        const unsigned char *t = p + 4, *d = p + 8;
        p += 12 + len;
        if (is4(t, "IHDR")) {
            if (len != 13) return bad;
            unsigned uw = be32(d), uh = be32(d + 4);
            if (uw < 1 || uw > IMG_MAX || uh < 1 || uh > IMG_MAX) return "image is over 512 px";
            depth = d[8], type = d[9], ch = type == 2 ? 3 : type == 4 ? 2 : type == 6 ? 4 : 1;
            if (type == 1 || type == 5 || type > 6 || d[12]) return "image must not be interlaced";
            if (depth != 8 && (ch != 1 || (depth != 1 && depth != 2 && depth != 4))) return "image must be 8-bit";
            w = (int)uw, h = (int)uh;
            if (type == 0)
                for (int i = 0; i < 1 << depth; ++i) pal[i] = 0xff000000u | (unsigned)(i * 255 / ((1 << depth) - 1)) * 0x10101u;
        } else if (type < 0) return bad; /* IHDR comes first */
        else if (is4(t, "PLTE") && type == 3 && len <= 768 && len % 3 == 0)
            for (npal = 0; npal < (int)len / 3; ++npal)
                pal[npal] = 0xff000000u | (unsigned)d[npal * 3] << 16 | (unsigned)d[npal * 3 + 1] << 8 | d[npal * 3 + 2];
        else if (is4(t, "tRNS") && type == 3)
            for (unsigned i = 0; i < len && i < 256; ++i) pal[i] = (pal[i] & 0xffffff) | (unsigned)d[i] << 24;
        else if (is4(t, "IDAT"))
            for (unsigned i = 0; i < len; ++i) *z++ = d[i];
        else if (is4(t, "IEND")) break;
    }
    if (type == 3 && !npal) return bad;
    int bpp = depth == 8 ? ch : 1;
    long row = 1 + ((long)w * ch * depth + 7) / 8;
    if (zinflate(sheet_file, z - sheet_file, sheet_raw, (long)h * row)) return bad;
    for (int y = 0; y < h; ++y) { /* each row's filter undone, then onto img_px premultiplied */
        unsigned char *r = sheet_raw + y * row + 1, *up = y ? r - row : 0, f = r[-1];
        if (f > 4) return bad;
        for (long i = 0; i < row - 1; ++i) {
            int a = i >= bpp ? r[i - bpp] : 0, bb = up ? up[i] : 0, c = up && i >= bpp ? up[i - bpp] : 0;
            int pa = __builtin_abs(bb - c), pb = __builtin_abs(a - c), pc = __builtin_abs(a + bb - 2 * c);
            r[i] = (unsigned char)(r[i] + (f == 1 ? a : f == 2 ? bb : f == 3 ? (a + bb) / 2 :
                                          f == 4 ? (pa <= pb && pa <= pc ? a : pb <= pc ? bb : c) : 0));
        }
        for (int x = 0; x < w; ++x) {
            const unsigned char *q = r + x * ch;
            unsigned c = ch == 1 ? pal[(r[x * depth / 8] >> (8 - depth - x * depth % 8)) & ((1 << depth) - 1)]
                                 : (type & 4 ? q[ch - 1] : 255u) << 24 | (unsigned)q[0] << 16 |
                                       (unsigned)q[type & 2 ? 1 : 0] << 8 | q[type & 2 ? 2 : 0];
            unsigned a = c >> 24;
            img_px[y * w + x] = a << 24 | ((c >> 16 & 255) * a + 127) / 255 << 16 | ((c >> 8 & 255) * a + 127) / 255 << 8 |
                                ((c & 255) * a + 127) / 255;
        }
    }
    img_w = w, img_h = h;
    return 0;
}
/* the image decoded last, boxed down (or up) to n x n, premultiplied */
static void img_scale(unsigned *out, int n) {
    for (int ty = 0; ty < n; ++ty)
        for (int tx = 0; tx < n; ++tx) {
            int x0 = tx * img_w / n, x1 = (tx + 1) * img_w / n, y0 = ty * img_h / n, y1 = (ty + 1) * img_h / n;
            if (x1 <= x0) x1 = x0 + 1;
            if (y1 <= y0) y1 = y0 + 1;
            unsigned sum[4] = { 0, 0, 0, 0 }, cnt = 0;
            for (int y = y0; y < y1; ++y)
                for (int x = x0; x < x1; ++x, ++cnt) {
                    unsigned p = img_px[y * img_w + x];
                    sum[0] += p >> 24, sum[1] += p >> 16 & 255, sum[2] += p >> 8 & 255, sum[3] += p & 255;
                }
            out[ty * n + tx] = sum[0] / cnt << 24 | sum[1] / cnt << 16 | sum[2] / cnt << 8 | sum[3] / cnt;
        }
}
static unsigned thumbs[NBUD][THUMB * THUMB];
static unsigned char thumb_ok[NBUD];
static int thumbs_done;
static const char *prev_load(const char *path, unsigned *out) {
    const char *why = png_decode(path);
    if (!why) img_scale(out, THUMB);
    return why;
}

/* ---- the toy's own pictures, 32 x 32 with a clear background, over the stock ones while Buddy Sets has a custom
 * buddy showing: collection/Poop.png, and Meal.png and Snack.png, the food that drops into its mouth ---- */

#define ART 32
enum { A_POOP, A_MEAL, A_SNACK, ARTS };
static const char *const art_file[ARTS] = { "collection/Poop.png", "collection/Meal.png", "collection/Snack.png" };
static unsigned art_px[ARTS][ART * ART];
static int art_state[ARTS]; /* 0 not tried, 1 loaded, 2 none */
static int art_ready(int k) {
    if (!art_state[k]) {
        char p[230];
        art_state[k] = png_decode(pj(p, cl.fdir, art_file[k], "", "")) ? 2 : 1;
        if (art_state[k] == 1) img_scale(art_px[k], ART);
    }
    return art_state[k] == 1;
}
static int art_mine(const buddy *b) { /* the toy's pictures are ours to draw: Buddy Sets on, a custom buddy, no pop-up over them */
    return cl.on && b->showing == CHOICE_CUSTOM && b->on_pet && !b->stats && !b->tm.gone;
}
static void draw_art(unsigned *fb, int k, int cx, int cy, float lit) { /* centred at (cx, cy) */
    for (int y = 0; y < ART; ++y)
        for (int x = 0; x < ART; ++x) {
            int X = cx - ART / 2 + x, Y = cy - ART / 2 + y;
            unsigned p = art_px[k][y * ART + x];
            float a = (float)(p >> 24) * (1 / 255.0f);
            if (a <= 0 || X < 0 || Y < 0 || X >= W || Y >= H) continue;
            col u = unpack(p); /* premultiplied */
            blend(&fb[Y * W + X], C(u.r / a * lit, u.g / a * lit, u.b / a * lit), a);
        }
}
/* The poops and the food where draw_pet_under and draw_pet put them. ponytail: drawn after render, so over the
 * buddy where the stock poop goes under it; a hook in render() fixes that if it ever shows */
static void draw_art_over(const buddy *b, unsigned *fb, int poops, int food) {
    float lit = b->tm.dark ? 0.2f : 1; /* render's dim(fb, 0.8f) with the light off */
    for (int i = 0; poops && i < b->tm.poops; ++i) draw_art(fb, A_POOP, i < 2 ? 48 + i * 36 : 327 - (i - 2) * 36, 244, lit);
    if (food) {
        float k = 1 - b->gift_t / 0.6f, S = size_of(b);
        draw_art(fb, b->gift == I_MEAL ? A_MEAL : A_SNACK, (int)b->x, (int)mixf(b->y - 140 * S - 30, b->y - 10 * S, k * k), lit);
    }
}

/* ---- the text page: a note, wrapped to the screen ---- */

#define WL_MAX 128
static unsigned short wl_a[WL_MAX], wl_n[WL_MAX]; /* each line's start and length in the note */
static int wl_cnt;
static void wrap_text(const char *s, int maxw) {
    const char *p = s;
    wl_cnt = 0;
    while (*p && wl_cnt < WL_MAX) {
        const char *q = p, *sp = 0, *end, *next;
        int w = 0, hard = 0;
        for (;; ++q) {
            if (!*q || *q == '\n') {
                hard = 1;
                break;
            }
            int cw = *q >= 32 && *q < 127 ? font_adv[*q - 32] : 0;
            if (w + cw > maxw) break;
            if (*q == ' ') sp = q;
            w += cw;
        }
        end = q;
        if (hard) next = *q ? q + 1 : q;
        else if (sp) end = sp, next = sp + 1;
        else next = q > p ? q : q + 1; /* a word wider than the screen is cut */
        wl_a[wl_cnt] = (unsigned short)(p - s), wl_n[wl_cnt++] = (unsigned short)(end - p);
        p = next;
    }
}
static int text_vis(void) { return (H - PG_HEAD - 12) / LINE_H; }
static int pg_x(void) { /* where a row's label starts: Classic's 20, Modern's 33, Minimal's beside its dot */
    return pop.style == POP_CLASSIC ? 20 : pop.style == POP_MODERN ? 33 : PG_X;
}
static void text_clamp(void) {
    int most = wl_cnt - text_vis();
    cl.scroll = cl.scroll > most ? most : cl.scroll;
    cl.scroll = cl.scroll < 0 ? 0 : cl.scroll;
}

/* ---- drawing ---- */

typedef struct { col bg, text, soft, accent, ontext; } pcol; /* page, ink, quieter ink, the chosen row's, ink on that */
static pcol page_cols(const palette *P) { /* Q2 Pod's pop-up colours, else Buddy's own */
    pcol c;
    if (pop.style) {
        c.bg = pop.box, c.text = pop.text, c.ontext = pop.pick_text;
        c.accent = pop.style == POP_CLASSIC ? pop.band[POP_ROW / 2] : pop.pick;
    } else
        c.bg = C(.07f, .07f, .07f), c.text = C(.667f, .667f, .667f), c.accent = c.ontext = P->glow;
    if (pop.style == POP_MINIMAL && cl.has_accent) c.accent = cl.accent_env; /* Minimal's pick is its dot, not its accent: coll_minimal_accent's */
    c.soft = cmix(c.bg, c.text, 0.55f);
    return c;
}
static void chevron(unsigned *fb, int cx, int cy, col c) { /* the arrow of a row with more inside */
    for (int y = cy - 8; y <= cy + 8; ++y)
        for (int x = cx - 8; x <= cx + 8; ++x) {
            if (x < 0 || y < 0 || x >= W || y >= H) continue;
            float fx = (float)x + 0.5f - (float)cx, fy = (float)y + 0.5f - (float)cy;
            float d = minf(seg(fx, fy, -3, -6, 3, 0), seg(fx, fy, 3, 0, -3, 6)) - 1.5f;
            blend(&fb[y * W + x], c, sat(0.5f - d));
        }
}
static void info_icon(unsigned *fb, int cx, int cy, col c) { /* an italic i in a circle */
    for (int y = cy - 11; y <= cy + 11; ++y)
        for (int x = cx - 11; x <= cx + 11; ++x) {
            if (x < 0 || y < 0 || x >= W || y >= H) continue;
            float fx = (float)x + 0.5f - (float)cx, fy = (float)y + 0.5f - (float)cy;
            float d = minf(absf(len(fx, fy) - 8.0f) - 1.0f, minf(seg(fx, fy, -1.2f, 3.2f, 0.7f, -1.5f) - 0.9f, len(fx - 1.4f, fy + 3.5f) - 1.2f));
            blend(&fb[y * W + x], c, sat(0.5f - d));
        }
}
/* An on/off row's switch as Q2 Pod's own settings rows have it: a small pill, its white knob to the right when
 * on, in the theme's accent, and to the left when off, grey; under Classic, as its lists, just the value on the right. */
#define SW_W 48
#define SW_H 24
static void draw_switch(unsigned *fb, const pcol *c, int x, int cy, int on, int sel) {
    if (pop.style == POP_CLASSIC) {
        const char *v = on ? "On" : "Off";
        text(fb, x + SW_W - text_w(v), cy - FONT_H / 2, v, sel ? c->ontext : c->text);
        return;
    }
    int over = pop.style == POP_MODERN && sel; /* on Modern's pick colour the pill is lightened, to show */
    col track = on ? (over ? cmix(pop.pick, C(1, 1, 1), 0.4f) : c->accent) : over ? cmix(pop.pick, pop.pick_text, 0.25f) : cmix(c->bg, c->text, 0.2f);
    col knob = C(1, 1, 1);
    rrect(fb, x, cy - SW_H / 2, SW_W, SW_H, SW_H / 2, &track, 1, 1);
    rrect(fb, on ? x + SW_W - SW_H + 2 : x + 2, cy - SW_H / 2 + 2, SW_H - 4, SW_H - 4, (SW_H - 4) / 2, &knob, 1, 1);
}
static void page_hilite(unsigned *fb, const pcol *c, int ry) { /* the chosen row, as the pop-up's style does it */
    if (pop.style == POP_CLASSIC) { /* the band's 32 rows stretched down the row, so its gradient stays soft */
        col fill[PG_ROW];
        for (int i = 0; i < PG_ROW; ++i) fill[i] = pop.band[i * POP_ROW / PG_ROW];
        rrect(fb, 0, ry, W, PG_ROW, 0, fill, PG_ROW, 1);
    } else if (pop.style == POP_MODERN) rrect(fb, 8, ry + 2, W - 16, PG_ROW - 4, (PG_ROW - 4) / 2, &pop.pick, 1, 1);
    else if (pop.style == POP_MINIMAL) rrect(fb, 32, ry + (PG_ROW - 6) / 2, 6, 6, 3, &pop.pick, 1, 1);
    else {
        col hl = cmix(c->bg, c->accent, 0.2f);
        rrect(fb, 12, ry + 2, W - 24, PG_ROW - 4, 10, &hl, 1, 1);
    }
}
static void page_head(unsigned *fb, const pcol *c, const palette *P, const char *title) { /* the page, and its title's strip */
    unsigned bg = pack(c->bg);
    for (int i = 0; i < W * H; ++i) fb[i] = bg;
    if (pop.style == POP_CLASSIC)
        for (int y = 0; y < PG_HEAD; ++y) {
            unsigned h = pack(pop.head[y * POP_ROW / PG_HEAD]);
            for (int x = 0; x < W; ++x) fb[y * W + x] = h;
        }
    unsigned line = pack(pop.style ? pop.frame : c->soft);
    for (int x = 0; x < W; ++x) fb[(PG_HEAD - 1) * W + x] = line;
    if (pop.style == POP_MODERN) { /* as its pages: a back arrow, then the title */
        for (int y = 0; y < PG_HEAD; ++y)
            for (int x = 22; x < 46; ++x) {
                float fx = (float)x + 0.5f - 34, fy = (float)y + 0.5f - (float)(PG_HEAD - 1) / 2;
                blend(&fb[y * W + x], pop.title, sat(0.5f - (minf(seg(fx, fy, 3, -7, -3, 0), seg(fx, fy, -3, 0, 3, 7)) - 1.4f)));
            }
        pop_text(fb, 56, (PG_HEAD - FONT_H) / 2, title, pop.title);
    } else
        pop_text(fb, (W - pop_w(title)) / 2, (PG_HEAD - FONT_H) / 2, title, pop.style ? pop.title : P->glow);
}
static void draw_toast(unsigned *fb, const pcol *c) { /* over the title's strip, so no row is hidden */
    if (cl.toast_t <= 0) return;
    int w = text_w(cl.toast) + 28, x = (W - w) / 2, y = (PG_HEAD - 1 - 28) / 2;
    col fill = cmix(c->bg, c->text, 0.18f);
    rrect(fb, x - 2, y - 2, w + 4, 32, 16, &c->accent, 1, 1);
    rrect(fb, x, y, w, 28, 14, &fill, 1, 1);
    text(fb, x + 14, y + (28 - FONT_H) / 2, cl.toast, c->text);
}
static void draw_main(const buddy *b, unsigned *fb, const pcol *c) {
    const palette *P = &pals[b->pal];
    page_head(fb, c, P, "Buddy Sets");
    for (int i = 0; i < PG_ROWS; ++i) {
        int ry = PG_HEAD + i * PG_ROW, sel = i == cl.sel, cy = ry + PG_ROW / 2;
        col ink = sel ? c->ontext : c->text;
        int lx = pg_x(), info = i == R_BOOTINFO || i == R_LOCKINFO || i == R_THEMEINFO;
        if (sel) page_hilite(fb, c, ry);
        if (info) { /* Read me: the information sign before it, greyed */
            ink = sel ? cmix(c->ontext, c->accent, 0.35f) : c->soft;
            info_icon(fb, lx + 9, cy, ink);
            pop_text(fb, lx + 26, ry + (PG_ROW - FONT_H) / 2, row_label[i], ink);
        } else
            pop_text(fb, lx, ry + (PG_ROW - FONT_H) / 2, row_label[i], ink);
        if (row_switch[i]) draw_switch(fb, c, W - 26 - SW_W, cy, i == R_MASTER ? cl.on : i == R_BOOT ? cl.boot : i == R_LOCK ? cl.lock : cl.theme, sel);
        else {
            if (i != R_SELECT && (pop.style != POP_CLASSIC || sel)) chevron(fb, W - PG_X - 4, cy, ink); /* Classic's arrow shows on the chosen row only */
            if (i == R_SELECT) {
                char v[24];
                if (cl.cur >= 0) put(v, bud_names[cl.cur]);
                else put(v, "None");
                int x = W - PG_X - text_w(v); /* right-aligned, clear of the screen edge */
                text(fb, x, ry + (PG_ROW - FONT_H) / 2, v, sel ? c->ontext : c->soft);
            }
        }
    }
}
static void draw_text(const buddy *b, unsigned *fb, const pcol *c) {
    page_head(fb, c, &pals[b->pal], note_title[cl.note]);
    const char *s = note_text[cl.note];
    int vis = text_vis();
    for (int i = 0; i < vis && cl.scroll + i < wl_cnt; ++i) {
        char ln[96];
        int k = cl.scroll + i, n = wl_n[k] < 95 ? wl_n[k] : 95;
        for (int j = 0; j < n; ++j) ln[j] = s[wl_a[k] + j];
        ln[n] = 0;
        text(fb, pg_x(), PG_HEAD + 8 + i * LINE_H, ln, c->text);
    }
    if (wl_cnt > vis) { /* where it is in the note */
        int top = PG_HEAD + 8, span = vis * LINE_H, bar = span * vis / wl_cnt, at = (span - bar) * cl.scroll / (wl_cnt - vis);
        rrect(fb, W - 22, top + at, 3, bar < 8 ? 8 : bar, 1.5f, &c->soft, 1, 1);
    }
}
static void blit_round(unsigned *fb, int x0, int y0, const unsigned *src) { /* a preview, its corners rounded, its own clear kept */
    const float r = 9, hw = THUMB * 0.5f;
    for (int y = 0; y < THUMB; ++y)
        for (int x = 0; x < THUMB; ++x) {
            unsigned p = src[y * THUMB + x];
            float qx = absf((float)x + 0.5f - hw) - hw + r, qy = absf((float)y + 0.5f - hw) - hw + r;
            float cov = sat(0.5f - (len(maxf(qx, 0), maxf(qy, 0)) + minf(maxf(qx, qy), 0) - r)), a = (float)(p >> 24) * (1 / 255.0f);
            if (a <= 0 || cov <= 0) continue;
            col u = unpack(p); /* premultiplied: divide the cover back out */
            blend(&fb[(y0 + y) * W + x0 + x], C(u.r / a, u.g / a, u.b / a), a * cov);
        }
}
static void draw_gallery(const buddy *b, unsigned *fb, const pcol *c) {
    char title[32];
    put(title, bud_names[cl.gsel]);
    page_head(fb, c, &pals[b->pal], title);
    for (int i = 0; i < NBUD; ++i) {
        int tx = GX + i % 3 * CELL_G + 4, ty = PG_HEAD + i / 3 * CELL_G + 4;
        if (i == cl.gsel) rrect(fb, tx - 3, ty - 3, THUMB + 6, THUMB + 6, 12, &c->accent, 1, 1);
        if (thumb_ok[i]) blit_round(fb, tx, ty, thumbs[i]);
        else {
            col g = cmix(c->bg, c->text, 0.15f);
            char nm[24];
            put(nm, bud_names[i]);
            rrect(fb, tx, ty, THUMB, THUMB, 9, &g, 1, 1);
            text(fb, tx + (THUMB - text_w(nm)) / 2, ty + (THUMB - FONT_H) / 2, nm, c->text);
        }
        if (i == cl.cur) { /* the one applied */
            col white = C(1, 1, 1);
            rrect(fb, tx + THUMB - 18, ty + 6, 12, 12, 6, &c->accent, 1, 1);
            rrect(fb, tx + THUMB - 15, ty + 9, 6, 6, 3, &white, 1, 1);
        }
    }
}
/* Return's menu again, with Buddy Sets under Pet: draw_menu's, in six rows */
static int menu6_y(void) { return (H - menu_h(MENU6_ROWS)) / 2; }
static void draw_menu6(const buddy *b, unsigned *fb) {
    const palette *P = &pals[b->pal];
    float in = sat(b->menu_t / 0.12f);
    char colour[24], pet[24], chosen[32];
    int y = menu6_y(), top = y + menu_top();
    col ink;
    dim(fb, 0.55f * in);
    put(put(colour, "Colour: "), pal_names[b->pal]);
    put(put(pet, "Tamagotchi: "), b->on_pet ? "On" : "Off");
    put(put(chosen, "Pet: "), choice_names[b->buddy_choice]);
    const char *rows[MENU6_ROWS] = { "Continue", colour, pet, chosen, "Buddy Sets", "Quit" };
    if (pop.style) {
        pop_box(fb, "Buddy", rows, MENU6_ROWS, y, b->sel, in);
        ink = cmix(pop.box, b->sel == 4 ? pop.pick_text : pop.text, in);
    } else {
        draw_box(fb, P, MENU_X, y, MENU_W, menu_h(MENU6_ROWS), in);
        rows_in_box(fb, rows, MENU6_ROWS, top, b->sel, P, in);
        ink = cmul(b->sel == 4 ? P->glow : C(.667f, .667f, .667f), in);
    }
    if (pop.style != POP_CLASSIC || b->sel == 4) /* Classic's arrow shows on the chosen row only */
        chevron(fb, MENU_X + MENU_W - 24, top + 4 * menu_row_h() + menu_row_h() / 2, ink);
}
static void coll_render(const buddy *b, unsigned *fb) {
    if (!cl.page) {
        buddy *m = (buddy *)b; /* render is const: the menu and the food are ours to hold back for one call */
        int menu = b->menu, mine = art_mine(b);
        int own_poops = mine && b->tm.poops > 0 && art_ready(A_POOP);
        int own_food = mine && b->gift_t > 0 && art_ready(b->gift == I_MEAL ? A_MEAL : A_SNACK);
        float food_t = b->gift_t;
        /* The stock poops stay in the pet's count, so its "!" and the Clean button still call for them; only their
         * stamp is blanked for this frame (marked made, and empty), then left to be made again. */
        if (own_poops) stamp_made[I_POOP] = 1, memset(stamps[I_POOP], 0, sizeof stamps[I_POOP]);
        if (own_food) m->gift_t = 0;
        m->menu = 0; /* the scene under the menu, without draw_menu's five rows */
        render(b, fb);
        m->menu = menu, m->gift_t = food_t;
        if (own_poops) stamp_made[I_POOP] = 0;
        if (own_poops || own_food) draw_art_over(b, fb, own_poops, own_food);
        if (menu) draw_menu6(b, fb);
        return;
    }
    pcol c = page_cols(&pals[b->pal]);
    if (cl.page == PG_MAIN) draw_main(b, fb, &c);
    else if (cl.page == PG_TEXT) draw_text(b, fb, &c);
    else draw_gallery(b, fb, &c);
    draw_toast(fb, &c);
}

/* ---- input ---- */

static void page_back(buddy *b) {
    cl.down = cl.gdown = 0, cl.wheel = 0;
    if (cl.page != PG_MAIN) {
        cl.page = PG_MAIN;
        return;
    }
    cl.page = PG_NONE; /* back to the menu, on its row */
    b->menu = 1, b->sel = 4, b->menu_t = 0, b->menu_wheel = 0, b->menu_down = 0;
}
static void text_open(int note) {
    cl.page = PG_TEXT, cl.note = note, cl.scroll = 0, cl.wheel = 0;
    wrap_text(note_text[note], W - pg_x() - 36);
}
static void gallery_open(void) {
    cl.page = PG_GALLERY, cl.gsel = cl.cur >= 0 ? cl.cur : 0, cl.gdown = 0, cl.wheel = 0;
    if (thumbs_done) return;
    thumbs_done = 1; /* once: the nine previews, read and boxed down */
    for (int i = 0; i < NBUD; ++i) {
        char p[230];
        thumb_ok[i] = !prev_load(pj(p, cl.fdir, "collection/previews/", bud_names[i], ".png"), thumbs[i]);
    }
}
static void gallery_pick(buddy *b) {
    if (!cl.on) return toast("Turn on Buddy Sets");
    if (coll_apply(b, cl.gsel, A_SHEET | (cl.boot ? A_BOOT : 0) | (cl.lock ? A_LOCK : 0) | (cl.theme ? A_THEME : 0))) cl.cur = cl.gsel, cl.dirty = 1;
}
static void main_activate(buddy *b, int row) {
    if (row_switch[row]) coll_toggle(b, row);
    else if (row == R_SELECT) gallery_open();
    else text_open(row == R_BOOTINFO ? 0 : row == R_LOCKINFO ? 1 : 2);
}
static int wheel_steps(int x) { /* whole steps of the wheel, clockwise (down) positive */
    int n = 0;
    for (cl.wheel += (float)x; cl.wheel <= -MENU_STEP; cl.wheel += MENU_STEP) ++n;
    for (; cl.wheel >= MENU_STEP; cl.wheel -= MENU_STEP) --n;
    return n;
}
static int gcell(int x, int y) { /* the gallery's cell at a touch, else -1 */
    int c = (x - GX) / CELL_G, r = (y - PG_HEAD) / CELL_G;
    return x < GX || y < PG_HEAD || c > 2 || r > 2 || r * 3 + c >= NBUD ? -1 : r * 3 + c;
}
static void page_input(buddy *b, char kind, char what, int x, int y) {
    int up = what == 'u', ret = kind == 'k' && up && x == KEY_RETURN, centre = kind == 'k' && up && x == KEY_CENTER;

    if (ret) return page_back(b);
    if (cl.page == PG_TEXT) {
        if (centre) return page_back(b);
        if (kind == 'w') cl.scroll += wheel_steps(x);
        else if (kind == 't' && what == 'd') cl.ty = y, cl.sc0 = cl.scroll, cl.moved = 0;
        else if (kind == 't' && what == 'm') {
            cl.moved |= __builtin_abs(y - cl.ty) > 8;
            cl.scroll = cl.sc0 - (y - cl.ty) / LINE_H;
        } else if (kind == 't' && up && !cl.moved && y < PG_HEAD) return page_back(b);
        text_clamp();
    } else if (cl.page == PG_GALLERY) {
        if (centre) gallery_pick(b);
        else if (kind == 'w') {
            cl.gsel += wheel_steps(x);
            cl.gsel = cl.gsel < 0 ? 0 : cl.gsel >= NBUD ? NBUD - 1 : cl.gsel;
        } else if (kind == 't' && what == 'd') {
            int i = gcell(x, y);
            cl.gdown = i + 1;
            if (i >= 0) cl.gsel = i;
        } else if (kind == 't' && up) {
            if (cl.gdown && gcell(x, y) == cl.gdown - 1) gallery_pick(b);
            else if (!cl.gdown && y < PG_HEAD) return page_back(b);
            cl.gdown = 0;
        }
    } else {
        int r = y >= PG_HEAD && (y - PG_HEAD) / PG_ROW < PG_ROWS ? (y - PG_HEAD) / PG_ROW : -1;
        if (centre) main_activate(b, cl.sel);
        else if (kind == 'w') {
            cl.sel += wheel_steps(x);
            cl.sel = cl.sel < 0 ? 0 : cl.sel >= PG_ROWS ? PG_ROWS - 1 : cl.sel;
        } else if (kind == 't' && what == 'd') {
            cl.down = r + 1;
            if (r >= 0) cl.sel = r;
        } else if (kind == 't' && up) {
            if (cl.down && r == cl.down - 1) main_activate(b, r);
            else if (!cl.down && y < PG_HEAD) return page_back(b);
            cl.down = 0;
        }
    }
}

/* Return's menu with its sixth row: menu_input's, row 4 opening the page and Quit moved to row 5 */
static int menu6_row(float X, float Y) {
    float y = Y - (float)(menu6_y() + menu_top());
    int r = y < 0 ? -1 : (int)y / menu_row_h();
    return X >= MENU_X && X < MENU_X + MENU_W && r >= 0 && r < MENU6_ROWS ? r : -1;
}
static void menu6_pick(buddy *b) {
    int s = b->sel;
    if (s == 4) {
        b->menu = 0, cl.page = PG_MAIN, cl.sel = 0, cl.down = 0, cl.wheel = 0;
        return;
    }
    b->sel = s == 5 ? 4 : s; /* menu_pick's own Quit is its fifth row */
    menu_pick(b);
    if (b->menu) b->sel = s;
}
static void menu6_input(buddy *b, char kind, char what, int x, int y) {
    if (kind == 'k' && what == 'u' && x == KEY_RETURN) b->menu = 0;
    else if (kind == 'k' && what == 'u' && x == KEY_CENTER) menu6_pick(b);
    else if (kind == 'w') {
        b->menu_wheel += (float)x;
        for (; b->menu_wheel <= -MENU_STEP; b->menu_wheel += MENU_STEP) b->sel += b->sel < MENU6_ROWS - 1;
        for (; b->menu_wheel >= MENU_STEP; b->menu_wheel -= MENU_STEP) b->sel -= b->sel > 0;
    } else if (kind == 't' && what == 'd') {
        int r = menu6_row((float)x, (float)y);
        b->menu_down = r + 1;
        if (r >= 0) b->sel = r;
    } else if (kind == 't' && what == 'u') {
        int r = menu6_row((float)x, (float)y);
        if (b->menu_down && r == b->menu_down - 1) menu6_pick(b);
        else if (!b->menu_down && (x < MENU_X || x >= MENU_X + MENU_W || y < menu6_y() || y >= menu6_y() + menu_h(MENU6_ROWS)))
            b->menu = 0; /* a tap off the box: back to it */
        b->menu_down = 0;
    }
}
/* One input datagram: the pages and the menu's six rows are ours, everything else fidget.c's */
static void coll_input(buddy *b, const char *s) {
    if (!cl.page && !b->menu) return input(b, s);
    char kind = s[0], what = s[0] && s[1] == ' ' ? s[2] : 0;
    const char *r = kind == 'w' || !what || !s[3] ? s + 1 : s + 3;
    int x = num(&r), y = num(&r);
    b->idle = 0;
    if (kind == 'w') { /* a pause or a reversal starts a whole step away, as wheel_rest does the others */
        int rest = b->rest_t >= WHEEL_REST;
        wheel_rest(b, x);
        if (rest || (float)x * cl.wheel < 0) cl.wheel = 0;
    }
    if (cl.page) page_input(b, kind, what, x, y);
    else menu6_input(b, kind, what, x, y);
}
/* Minimal's accent. Read the same active card-theme copy as Q2 Pod:
 * the selected installed theme's .pick copy takes precedence over the Theme Studio copy.
 * If neither active theme defines an accent, use Minimal's configured preset. */
static const char *config_ini = "/mnt/data/config.ini";
static const char *card_theme = "/mnt/data/q2pod-theme";
static const char *picked_theme = "/mnt/data/q2pod-theme.pick";
static const unsigned accent_light[11] = { 0x6e6e6e, 0xeb2f56, 0x30929b, 0x9a8446, 0x447cdd, 0xcb681e,
                                           0x9d4f7a, 0x6e6e6e, 0x778e4c, 0x447cdd, 0xc96396 };
static int ci_eq(const char *s, const char *w, int n) {
    for (int i = 0; i < n; ++i) {
        char a = s[i], b = w[i];
        if (a >= 'A' && a <= 'Z') a = (char)(a + 32);
        if (b >= 'A' && b <= 'Z') b = (char)(b + 32);
        if (a != b) return 0;
    }
    return 1;
}
static int hex_digit(char c) {
    return c >= '0' && c <= '9' ? c - '0' :
           c >= 'a' && c <= 'f' ? c - 'a' + 10 :
           c >= 'A' && c <= 'F' ? c - 'A' + 10 : -1;
}
/* Read the accent from Q2 Pod's active theme copy, accepting LF and CRLF. */
static int coll_card_theme_accent(col *out) {
    long n = fs_read_all(picked_theme, copybuf, COPY_CHUNK - 1);
    if (n <= 0) n = fs_read_all(card_theme, copybuf, COPY_CHUNK - 1);
    if (n <= 0) return 0;
    copybuf[n] = 0;
    for (const char *p = (const char *)copybuf; *p;) {
        const char *e = p;
        while (*e && *e != '\n') ++e;
        const char *last = e;
        if (last > p && last[-1] == '\r') --last;
        if (last - p == 14 && p[0] == 'a' && p[1] == 'c' && p[2] == 'c' && p[3] == 'e' &&
            p[4] == 'n' && p[5] == 't' && p[6] == ' ' && p[7] == '#') {
            unsigned rgb = 0;
            int valid = 1;
            for (int i = 8; i < 14; ++i) {
                int h = hex_digit(p[i]);
                if (h < 0) valid = 0;
                else rgb = (rgb << 4) | (unsigned)h;
            }
            if (valid) { *out = unpack(rgb); return 1; }
        }
        p = *e ? e + 1 : e;
    }
    return 0;
}
static void coll_minimal_accent(void) {
    cl.has_accent = 0;
    if (pop.style != POP_MINIMAL) return;
    if (coll_card_theme_accent(&cl.accent_env)) {
        cl.has_accent = 1;
        return;
    }
    long n = fs_read_all(config_ini, copybuf, COPY_CHUNK - 1);
    int in = 0, val = -1;
    if (n > 0) {
        copybuf[n] = 0;
        for (const char *p = (const char *)copybuf; *p;) {
            const char *e = p, *q = p;
            while (*e && *e != '\n') ++e;
            while (q < e && (*q == ' ' || *q == '\t' || *q == '\r')) ++q;
            if (*q == '[') in = ci_eq(q + 1, "ipod]", 5);
            else if (in && e - q >= 14 && ci_eq(q, "minimal_accent", 14) &&
                     (q + 14 == e || q[14] == ' ' || q[14] == '\t' || q[14] == '=')) {
                const char *v = q + 14;
                while (v < e && (*v == ' ' || *v == '\t')) ++v;
                if (v < e && *v == '=') ++v;
                while (v < e && (*v == ' ' || *v == '\t')) ++v;
                int parsed = 0, digits = 0;
                while (v < e && *v >= '0' && *v <= '9') {
                    if (parsed > 100) { digits = 0; break; }
                    parsed = parsed * 10 + (*v++ - '0');
                    digits = 1;
                }
                if (digits && parsed < 11) val = parsed;
            }
            p = *e ? e + 1 : e;
        }
    }
    if (val < 0) val = 0; /* Q2 Pod defaults to Graphite */
    cl.accent_env = unpack(accent_light[val]);
    cl.has_accent = 1;
}
static void coll_step(float dt) {
    if (cl.toast_t > 0) cl.toast_t -= dt;
}
static int coll_lively(const buddy *b) { return cl.page ? cl.toast_t > 0 : lively(b); }
