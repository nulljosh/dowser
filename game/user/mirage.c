/* mirage: Mirage, a side-on desert platformer, as a ring-3 program. The world, the story and the rules are
 * user/mirage_core.h; this file draws them and feeds them keys. All of it is ours, the pixel art included.
 *
 * The room is 40 by 20 tiles. A tile is as many logical pixels as fit (15 or 16 in the i386 window, 14 in the Pi's),
 * and the 16 by 16 sprites and the flat scenery behind each room scale with it. a and d (or Left and Right) walk, w
 * (or Up) jumps, space swings Pina's staff once Wren has it, s (or Down, Enter) talks, reads signs and turns the page.
 * Esc closes. A title card waits for the first key.
 *
 * Same clock as user/bricks.c: one step per kernel tick from SYS_TASKS, a frame at most every third tick. '.' turns
 * step mode on and off: the clock stops and each n runs five steps, so Surf (games/mirage) and the check can play on a
 * busy machine without missing a jump. Every step prints the state line ("mirage: at ...") when it changed, and n
 * prints it with the mobs line.
 *
 * tools/checks/ring3-mirage-check.py plays the whole route from the boot line (open=mira) in step mode and compares
 * the end with the host's; tools/checks/mirage-core-check.py plays it on the host. */
#include "jtsys.h"
#include "libjt/text.h"
#include "libjt/hires.h"

static void say(const char *s) { unsigned n = 0; while (s[n]) n++; jt_write(1, s, n); }
#define AR_DATA JT_DATA
#define AR_SAY(s) say(s)
#include "mirage_core.h"
#include "mirage_sprites.h"   /* the pixel art: tools/gen/mirage_art.py draws it */

#define HUD   34
#define INK   0x001C1C1E
#define CREAM 0x00FAF8F4
#define HINT  0x0075726E
#define DARK  0x00141311
#define CLAY  0x00B5502C

static const char HEART[6][8] = {".rr.rr.", "rrrrrrr", "rrrrrrr", ".rrrrr.", "..rrr..", "...r..."};

/* each room's sky, rock face, the lip on top of the rock, and its ledges */
static const unsigned SKY[AR_ROOMS]  = {0x0074BDEB, 0x0086C7EE, 0x00171C28, 0x0098CFF3, 0x003F69AE};
static const unsigned DEEP[AR_ROOMS] = {0x00B8904E, 0x00722A1E, 0x0033384A, 0x00C9C2B2, 0x0055201A};

static struct jt_window_info win JT_DATA = {0, 0, 0, 0};
static int T JT_DATA = 16, ox JT_DATA = 0, oy JT_DATA = 0, vw JT_DATA = 0, vh JT_DATA = 0, camx JT_DATA = 0, camy JT_DATA = 0, par JT_DATA = 0;
static int stepping JT_DATA = 0, dirty JT_DATA = 1, title JT_DATA = 1, touch JT_DATA = 0;   /* touch: no keyboard hints */
#ifdef MIRAGE_EMBED
static int wrist = 0;   /* the Apple Watch: a closer view, and words that fit a narrow screen */
#else
#define wrist 0
#endif

__attribute__((unused)) static int utoa10(unsigned v, char *buf) {   /* unused in the web build */
    char tmp[12]; int tn = 0, n = 0;
    do { tmp[tn++] = (char)('0' + v % 10); v /= 10; } while (v);
    while (tn) buf[n++] = tmp[--tn];
    buf[n] = 0;
    return n;
}
__attribute__((unused)) static unsigned now(void) { struct jt_tasks t = {0, 0, 0, 0, 0}; jt_tasks(&t, 0); return t.ticks; }
static void rect(int x, int y, int w, int h, unsigned c) { if (w > 0 && h > 0) jt_fill(&win, x, y, w, h, c); }
/* room pixels to window pixels, through the camera; the far scenery sets par and slides sideways at half speed */
static int sx(int px) { return ox + (px - (par ? camx / 2 : camx)) * T / AR_T; }
static int sy(int py) { return oy + (py - camy) * T / AR_T; }
static void box(int x, int y, int w, int h, unsigned c) { rect(sx(x), sy(y), sx(x + w) - sx(x), sy(y + h) - sy(y), c); }   /* in room pixels */

/* a trapezoid in room pixels: top edge xl0..xr0 at y0, bottom edge xl1..xr1 at y1, filled a window row at a time */
static void trap(int y0, int y1, int xl0, int xr0, int xl1, int xr1, unsigned c) {
    int a = sy(y0), b = sy(y1);
    for (int y = a; y < b; y++) {
        int t = b > a ? (y - a) * 256 / (b - a) : 0;
        int l = xl0 + (xl1 - xl0) * t / 256, r = xr0 + (xr1 - xr0) * t / 256;
        rect(sx(l), y, sx(r) - sx(l), 1, c);
    }
}
static void disc(int cx, int cy, int r, unsigned c) {   /* a filled circle in room pixels */
    int a = sy(cy - r), b = sy(cy + r), R = r * T / AR_T, CY = sy(cy);
    for (int y = a; y < b; y++) {
        int dy = y - CY, w = 0;
        while ((w + 1) * (w + 1) + dy * dy <= R * R) w++;
        rect(sx(cx) - w, y, 2 * w, 1, c);
    }
}

/* A tile is as big as shows about 11 rows of the room (the camera follows Wren through the rest), and never so big
   that fewer than 18 columns show. A window taller than it is wide shows all 20 rows instead. A window big enough for the whole room shows it all, centred. */
static void layout(void) {
    int W = (int)win.width, H = (int)win.height - HUD;
    T = H / 11 < W / 18 ? H / 11 : W / 18;
    if (H > W) T = (H + AR_H - 1) / AR_H;   /* a tall window (a phone held upright): the whole room's height, as wide as fits */
    if (T < 8) T = 8;
    if (T > 64) T = 64;
    if (wrist) T = 16;
    vw = (W * AR_T + T - 1) / T; vh = H * AR_T / T;        /* the view in room pixels; rounded up, or a black line shows at the edge */
    if (vw > AR_W * AR_T) vw = AR_W * AR_T;
    if (vh > AR_H * AR_T) vh = AR_H * AR_T;
    ox = (W - vw * T / AR_T) / 2; oy = HUD + (H - vh * T / AR_T) / 2;
}
static void follow(void) {   /* the camera keeps Wren a little left of centre in her direction and low in the view */
    int x = ar_fl(ar.x) + 8 - vw / 2 + ar.face * vw / 8, y = ar_fl(ar.y) + 8 - vh * 3 / 5;
    camx = x < 0 ? 0 : x > AR_W * AR_T - vw ? AR_W * AR_T - vw : x;
    camy = y < 0 ? 0 : y > AR_H * AR_T - vh ? AR_H * AR_T - vh : y;
}

/* sprite id from the sheet at room pixel x, y, mirrored when face < 0, scaled to the tile size a device pixel at a
   time (no gaps at odd sizes), never over the HUD */
static void blit(int id, int x, int y, int face) {
    const struct mg_spr *sp = &MG_SPR[id];
    int k = jt_scale(&win), W = (int)win.width * k, H = (int)win.height * k;
    int x0 = sx(x) * k, x1 = sx(x + sp->w) * k, y0 = sy(y) * k, y1 = sy(y + sp->h) * k, top = oy * k;
    if (x1 <= x0 || y1 <= y0) return;
    for (int dy = y0 < top ? top : y0; dy < y1 && dy < H; dy++) {
        const unsigned char *src = MG_SHEET + (sp->y + (dy - y0) * sp->h / (y1 - y0)) * MG_SHEET_W + sp->x;
        unsigned *row = win.pixels + (unsigned)dy * (unsigned)W;
        for (int dx = x0 < 0 ? 0 : x0; dx < x1 && dx < W; dx++) {
            int i = (dx - x0) * sp->w / (x1 - x0);
            unsigned char c = src[face < 0 ? sp->w - 1 - i : i];
            if (c) row[dx] = MG_PAL[c];
        }
    }
}

static void adobe(int x, int w, int h, unsigned wall, unsigned shade, unsigned door) {   /* a flat-roofed adobe house on the street */
    int y = 304 - h;
    box(x, y, w, h, wall);
    box(x, y, w, 4, shade);
    box(x + w - 6, y + 4, 6, h - 4, shade);                                    /* its shaded side */
    for (int k = 6; k < w - 4; k += 14) box(x + k, y + 4, 3, 3, 0x008E5A34);   /* the roof beams poking out */
    box(x + w / 2 - 8, 304 - 28, 16, 28, 0x00FFFFFF);                          /* a white door frame */
    box(x + w / 2 - 6, 304 - 26, 12, 26, door);
    box(x + 7, y + 13, 12, 11, 0x00FFFFFF); box(x + 8, y + 14, 10, 9, 0x00314A6E);
    if (w > 60) { box(x + w - 21, y + 13, 12, 11, 0x00FFFFFF); box(x + w - 20, y + 14, 10, 9, 0x00314A6E); }
    box(x + 4, y + h - 10, 8, 10, 0x00C2454B); box(x + 5, y + h - 14, 6, 5, 0x004FA046);   /* a pot of geraniums */
}
static void saguaro(int x, int h, unsigned c) {
    box(x, 304 - h, 7, h, c);
    box(x - 8, 304 - h * 2 / 3, 8, 5, c); box(x - 8, 304 - h * 2 / 3 - 14, 5, 14, c);
    box(x + 7, 304 - h / 2, 8, 5, c); box(x + 10, 304 - h / 2 - 12, 5, 12, c);
}

static void cloud(int x, int y, int w, unsigned c) {   /* a flat cloud: a bar with two humps */
    box(x, y, w, 8, c); disc(x + w / 3, y + 2, 7, c); disc(x + w * 2 / 3, y + 1, 9, c);
}
static void bird(int x, int y) { box(x, y, 3, 1, 0x006B4423); box(x + 3, y - 1, 1, 1, 0x006B4423); box(x + 4, y, 3, 1, 0x006B4423); }

/* The flat scenery behind each room: no gradients, a few layered shapes in the room's own colours. The far layer
   (par = 1) slides at half speed as the camera moves; the near layer stands on the ground with the tiles. */
static void scenery(void) {
    int t = ar.steps;
    par = 1;
    switch (ar.room) {
    case 0:   /* the town of Dry Creek: the sun, clouds, two far mesas */
        disc(470, 64, 24, 0x00FFD84A);
        cloud(80 + (t / 40) % 60, 46, 60, 0x00FFFFFF); cloud(300 - (t / 60) % 40, 70, 44, 0x00FFFFFF);
        trap(150, 304, 70, 250, 10, 330, 0x00C98A6E);
        box(90, 150, 140, 4, 0x00DCA389);
        trap(196, 304, 400, 520, 350, 620, 0x00B97A62);
        trap(236, 304, 0, 640, 0, 640, 0x00A9A86A);
        bird(200, 100); bird(214, 96);
        break;
    case 1:   /* Red Canyon: two walls of cliffs behind, the far one paler */
        disc(120, 56, 16, 0x00FFE27A);
        cloud(240, 40, 50, 0x00FFFFFF);
        box(0, 190, 110, 114, 0x00C97B66); box(110, 220, 90, 84, 0x00C97B66); box(200, 176, 150, 128, 0x00C97B66);
        box(350, 206, 120, 98, 0x00C97B66); box(470, 166, 170, 138, 0x00C97B66);
        for (int k = 0; k < 6; k++) box(214 + k * 22, 186 + (k % 2) * 8, 4, 40, 0x00B86A56);   /* strata */
        box(0, 190, 110, 3, 0x00DB9A84); box(200, 176, 150, 3, 0x00DB9A84); box(470, 166, 170, 3, 0x00DB9A84);
        trap(150, 176, 240, 300, 226, 314, 0x00C97B66);   /* a butte's cap */
        break;
    case 2:   /* the Cholla Caves: the back wall's blotches and a few blue crystals */
        for (int k = 0; k < 18; k++) box((k * 97) % 600 + 20, (k * 53) % 240 + 30, 12 + k % 3 * 8, 6 + k % 2 * 4, 0x00202638);
        for (int k = 0; k < 8; k++) {
            int x = (k * 131) % 560 + 50, y = (k * 71) % 180 + 70;
            unsigned c = (t / 25 + k) % 6 ? 0x005FB0FF : 0x00FFE27A;   /* now and then one glints */
            box(x, y, 4, 9, c); box(x - 3, y + 3, 10, 3, c);
        }
        break;
    case 3:   /* the Salt Flats: pale far ranges and a white plain to the edge of the world */
        disc(80, 60, 14, 0x00FFFFFF);
        trap(170, 280, 40, 160, 0, 260, 0x00A9B9CF);
        trap(200, 280, 300, 380, 220, 470, 0x00BCC9DA);
        trap(150, 280, 520, 600, 440, 640, 0x0096A8C2);
        box(0, 276, 640, 28, 0x00F4F1EA);
        for (int k = 0; k < 5; k++) box(40 + k * 130 + (t / 30 + k * 7) % 20, 268 + k % 2 * 4, 24, 1, 0x00FFFFFF);   /* heat shimmer */
        break;
    case 4:   /* the Mesa at sundown: a low sun, flat clouds, the land far below */
        trap(220, 262, 300, 420, 260, 470, 0x00335A94); trap(236, 262, 440, 580, 400, 640, 0x00335A94);   /* far mesas */
        disc(130, 150, 46, 0x00FFC94A);
        box(84, 150, 92, 4, 0x003F69AE); box(90, 166, 80, 4, 0x003F69AE);   /* the sun striped by haze */
        cloud(220, 70, 180, 0x00E8707A); cloud(40, 40, 110, 0x00E8707A); cloud(440, 100, 90, 0x00F29A6B);
        box(0, 262, 640, 42, 0x00365A92);
        box(0, 284, 640, 20, 0x002B4A7A);
        bird(380, 60); bird(394, 66); bird(366, 66);
        break;
    }
    par = 0;
    switch (ar.room) {   /* the near layer */
    case 0:
        adobe(84, 68, 56, 0x00E8C08E, 0x00C99B66, 0x003B7BC6);
        adobe(250, 84, 70, 0x00F0D3A6, 0x00D1AE7A, 0x004F8A3C);
        adobe(470, 60, 48, 0x00E8C08E, 0x00C99B66, 0x00C2454B);
        box(196, 284, 20, 20, 0x00A39A8C); box(194, 280, 24, 5, 0x008E8678); box(204, 262, 2, 18, 0x006B4423);   /* the dry well */
        box(198, 262, 16, 3, 0x006B4423);
        saguaro(590, 64, 0x003F8F3A);
        saguaro(18, 40, 0x004FA046);
        for (int k = 0; k < 6; k++) box(352 + k * 9, 292, 3, 12, 0x008E5A34);   /* a fence */
        box(350, 294, 52, 2, 0x008E5A34);
        break;
    case 1:
        box(0, 246, 80, 58, 0x00A8473A); box(140, 262, 120, 42, 0x00A8473A); box(330, 240, 100, 64, 0x00A8473A);
        box(520, 256, 120, 48, 0x00A8473A);
        box(0, 246, 80, 3, 0x00C8644E); box(330, 240, 100, 3, 0x00C8644E);
        saguaro(300, 46, 0x003F8F3A); saguaro(610, 34, 0x004FA046);
        for (int k = 0; k < 4; k++) disc(60 + k * 150, 300, 6, 0x006E8F3A);   /* brush */
        break;
    case 2:   /* hanging rock and roots */
        for (int k = 0; k < 9; k++) { int x = 40 + k * 68 + (k % 3) * 9; trap(16, 40 + (k % 4) * 9, x, x + 18, x + 9, x + 9, 0x002C3242); }
        box(120, 16, 2, 30, 0x004FA046); box(118, 40, 6, 2, 0x004FA046); box(410, 16, 2, 22, 0x004FA046);
        break;
    case 3:   /* a bleached skull and a dead tree on the plain */
        box(110, 298, 10, 6, 0x00FFFFFF); box(106, 296, 4, 3, 0x00FFFFFF); box(120, 296, 4, 3, 0x00FFFFFF); box(112, 300, 2, 2, 0x00A39A8C);
        box(380, 250, 4, 54, 0x00A39A8C); box(368, 262, 12, 3, 0x00A39A8C); box(384, 272, 12, 3, 0x00A39A8C); box(368, 252, 3, 10, 0x00A39A8C);
        break;
    case 4:   /* a lone juniper at the rim */
        box(80, 270, 4, 34, 0x006B4423); disc(82, 262, 12, 0x003F6E3A); disc(74, 270, 8, 0x003F6E3A);
        break;
    }
}

/* small things on top of the ground: tufts of grass in town and the canyon, pebbles in the caves, salt crystals */
static void dressing(void) {
    int r = ar.room;
    for (int tx = 0; tx < AR_W; tx++)
        for (int ty = 1; ty < AR_H; ty++) {
            if (AR_MAP[r][ty][tx] != '#' || ar_solid(r, tx, ty - 1) || AR_MAP[r][ty - 1][tx] != '.') continue;
            int h = (tx * 37 + ty * 11 + r * 5) % 9, x = tx * AR_T, y = ty * AR_T;
            if (h > 2) continue;
            if (r == 0 || r == 1 || r == 4) { box(x + 4 + h * 3, y - 3, 1, 3, 0x005FA83E); box(x + 6 + h * 3, y - 4, 1, 4, 0x005FA83E); box(x + 8 + h * 3, y - 2, 1, 2, 0x005FA83E); }
            else if (r == 2) box(x + 5 + h * 2, y - 2, 4, 2, 0x006E655B);
            else { box(x + 3 + h * 4, y - 2, 2, 2, 0x00FFFFFF); box(x + 9, y - 1, 2, 1, 0x00FFFFFF); }
        }
}

static void tiles(void) {
    int r = ar.room;
    for (int ty = 0; ty < AR_H; ty++)
        for (int tx = 0; tx < AR_W; tx++) {
            char c = AR_MAP[r][ty][tx];
            int x = sx(tx * AR_T), y = sy(ty * AR_T);
            if (x + T <= ox || y + T <= oy || x >= ox + vw * T / AR_T || y >= oy + vh * T / AR_T) continue;
            if (c == '.' && ty == AR_H - 1 && (tx == 0 || tx == AR_W - 1 || AR_MAP[r][ty][tx - 1] == '#' || AR_MAP[r][ty][tx + 1] == '#' || AR_MAP[r][ty][tx - 1] == '.')) {
                rect(x, y, T, T, DEEP[r]); rect(x, y + T / 2, T, T - T / 2, 0x00120E0C);   /* a pit: the drop goes on down */
                continue;
            }
            if (c == '.') continue;
            if (c == '#') blit((ty == 0 || !ar_solid(r, tx, ty - 1) ? MG_ROCK_TOP_0 : MG_ROCK_0) + 2 * r, tx * AR_T, ty * AR_T, 1);
            else if (c == '=') blit(MG_LEDGE, tx * AR_T, ty * AR_T, 1);
            else if (c == '^') blit(MG_SPINES, tx * AR_T, ty * AR_T, 1);
            else if (c == '|' && !ar.gate) blit(MG_GATE, tx * AR_T, ty * AR_T, 1);
            else if (c == 'W') blit(ar.king_dead ? MG_SPRING_WET : MG_SPRING_DRY, tx * AR_T, ty * AR_T, (ar.steps / 20) % 2 ? 1 : -1);
        }
    if (r == AR_ROOMS - 1 && ar.king_dead) {   /* the water spills off the shelf and runs west along the floor */
        box(37 * AR_T + 4, 14 * AR_T, 8, 5 * AR_T, 0x003B7BC6);
        box(0, 19 * AR_T, 38 * AR_T, 4, 0x003B7BC6);
    }
}

static void mobs(void) {
    for (int i = 0; i < ar.nmob; i++) {
        const struct ar_mob *m = &ar.mob[i];
        if (m->room != ar.room || m->hp <= 0) continue;
        if (m->hurt && (m->hurt / 4) % 2) continue;   /* blink while hurt */
        int x = ar_fl(m->x), y = ar_fl(m->y);
        switch (m->kind) {
        case AR_PINA_K: blit(MG_PINA, x, y, 1); break;
        case AR_TICO_K: blit(MG_TICO, x, y, -1); break;
        case AR_SIGN_K: blit(MG_SIGN, x, y, 1); break;
        case AR_SCORP:  blit(MG_SCORP_0 + (m->t / 12) % 2, x, y, -m->face); break;
        case AR_BAT:    blit(MG_BAT_0 + (m->t / 10) % 2, x, y, 1); break;
        case AR_KING_K: blit(MG_KING_0 + (m->t / 6) % 2, x, y, m->face); break;
        case AR_KEY:    blit(MG_KEY, x, y + ((m->t / 20) % 2), 1); break;
        case AR_PEAR:   blit(MG_PEAR, x, y, 1); break;
        }
    }
}

static void wren(void) {
    if (ar.inv && (ar.inv / 5) % 2) return;
    int x = ar_fl(ar.x), y = ar_fl(ar.y);
    blit(!ar.ground ? MG_WREN_JUMP : ar.walk_t && (ar.steps / 8) % 2 ? MG_WREN_STEP : MG_WREN_STAND, x, y, ar.face);
    if (ar.staff) {   /* Pina's staff: held upright, or out level while it swings */
        if (ar.swing >= 4 && ar.swing <= 12) box(ar.face > 0 ? x + 12 : x - 12, y + 9, 16, 2, 0x008E5A34);
        else box(ar.face > 0 ? x + 12 : x + 2, y + 1, 2, 14, 0x008E5A34);
    }
}

static void hud(void) {
    int W = (int)win.width;
    rect(0, 0, W, HUD, CREAM);
    rect(0, HUD - 1, W, 1, 0x00D9D3CA);
    int x = jt_text_draw(&win, JT_FACE_BOLD, wrist ? 8 : 14, 9, INK, AR_ROOM_NAME[ar.room]) + (wrist ? 8 : 16);
    for (int i = 0; i < AR_HP; i++)
        for (int j = 0; j < 6; j++)
            for (int k = 0; k < 7; k++)
                if (HEART[j][k] == 'r') rect(x + i * 18 + k * 2, 11 + j * 2, 2, 2, i < ar.hp ? CLAY : 0x00D9D3CA);
    x += AR_HP * 18 + (wrist ? 4 : 10);
    if (ar.staff && !wrist) x = jt_text_draw(&win, JT_FACE_BODY, x, 9, INK, "Staff") + 12;
    if (ar.key) x = jt_text_draw(&win, JT_FACE_BODY, x, 9, 0x00A87A10, "Key") + 12;
    const char *keys = stepping ? "Step mode: n steps, . resumes" : touch ? "" : "a d walk   w jump   space swing   s talk";
    int kw = jt_text_width(JT_FACE_BODY, keys);
    if (W - kw - 14 > x + 10) jt_text_draw(&win, JT_FACE_BODY, W - kw - 14, 9, HINT, keys);
}

/* the page of a script, in a dark card at the top of the room: a speaker's name in bold, then the line */
static void card(const char *line, const char *foot) {
    int lh = jt_text_height(JT_FACE_BODY);
    int x = ox + T / 2, w = vw * T / AR_T - T, y = oy + T / 2;
    char name[16]; int n = 0, nw = 0;
    while (line[n] && line[n] != ':' && n < 14) n++;
    if (line[n] == ':' && line[n + 1] == ' ') {
        for (int i = 0; i < n; i++) name[i] = line[i];
        name[n] = 0; nw = jt_text_width(JT_FACE_BOLD, name) + 8; line += n + 2;
    } else name[0] = 0;
    /* the line in up to three rows that fit the card, broken at spaces; the speaker's name sits in front of the first */
    char rows[6][96]; int nr = 0, pad = wrist ? 8 : 16;
    const char *p = line;
    while (*p && nr < (wrist ? 6 : 3)) {
        int room = w - 2 * pad - (nr == 0 ? nw : 0), best = 0, k = 0;
        while (p[k] && k < 95) {
            rows[nr][k] = p[k]; rows[nr][k + 1] = 0;
            if ((p[k + 1] == ' ' || !p[k + 1]) && jt_text_width(JT_FACE_BODY, rows[nr]) <= room) best = k + 1;
            if (jt_text_width(JT_FACE_BODY, rows[nr]) > room && best) break;
            k++;
        }
        if (!best) best = k;
        rows[nr][best] = 0; p += best;
        while (*p == ' ') p++;
        nr++;
    }
    int h = lh * (nr + 1) + 26;
    rect(x, y, w, h, DARK);
    rect(x, y + h - 3, w, 3, CLAY);
    if (name[0]) jt_text_draw(&win, JT_FACE_BOLD, x + pad, y + 12, 0x00F2C14E, name);
    for (int i = 0; i < nr; i++) jt_text_draw(&win, JT_FACE_BODY, x + pad + (i == 0 ? nw : 0), y + 12 + i * lh, CREAM, rows[i]);
    jt_text_draw(&win, JT_FACE_BODY, x + pad, y + 12 + nr * lh, 0x009C958A, foot);
}

/* the title's wordmark, a 5 by 7 pixel letter each: D O W S E R (the game was called Mirage until 2026-12-30) */
static const char *const GLYPH[6][7] = {
    {"####.", "#...#", "#...#", "#...#", "#...#", "#...#", "####."},
    {".###.", "#...#", "#...#", "#...#", "#...#", "#...#", ".###."},
    {"#...#", "#...#", "#...#", "#.#.#", "#.#.#", "##.##", "#...#"},
    {".####", "#....", "#....", ".###.", "....#", "....#", "####."},
    {"#####", "#....", "#....", "####.", "#....", "#....", "#####"},
    {"####.", "#...#", "#...#", "####.", "#.#..", "#..#.", "#...#"},
};
static void wordmark(int x, int y, int p) {   /* "DOWSER" with p-pixel blocks and a terracotta drop shadow */
    for (int pass = 0; pass < 2; pass++)
        for (int l = 0; l < 6; l++)
            for (int j = 0; j < 7; j++)
                for (int i = 0; i < 5; i++)
                    if (GLYPH[l][j][i] == '#')
                        rect(x + (l * 6 + i) * p + (pass ? 0 : p / 2), y + j * p + (pass ? 0 : p / 2), p, p, pass ? INK : CLAY);
}

static void title_card(void) {
    int VW = vw * T / AR_T, VH = vh * T / AR_T;
#ifdef MIRAGE_EMBED
    if (wrist) {   /* the name, then how one finger plays it */
        static const char *const how[] = {"Hold a side to walk", "Flick up to jump", "Tap to talk or swing"};
        int cw = VW - 12, ch = VH - 24, x = ox + 6, y = oy + 12, lh = jt_text_height(JT_FACE_BODY), p = cw * 3 / 4 / 36;
        rect(x, y, cw, ch, CREAM);
        rect(x, y + ch - 4, cw, 4, CLAY);
        wordmark(x + (cw - 36 * p) / 2, y + 14, p);
        int ty = y + 14 + 7 * p + 14;
        for (int i = 0; i < 3; i++) jt_text_draw(&win, JT_FACE_BODY, x + (cw - jt_text_width(JT_FACE_BODY, how[i])) / 2, ty + i * lh, HINT, how[i]);
        jt_text_draw(&win, JT_FACE_BOLD, x + (cw - jt_text_width(JT_FACE_BOLD, "Tap to start")) / 2, y + ch - lh - 12, CLAY, "Tap to start");
        return;
    }
#endif
    int cw = VW * 2 / 3, ch = VH / 2, x = ox + (VW - cw) / 2, y = oy + VH / 6;
    rect(x, y, cw, ch, CREAM);
    rect(x, y + ch - 4, cw, 4, CLAY);
    int p = cw / 2 / 36; if (p < 2) p = 2;
    int lh = jt_text_height(JT_FACE_BODY);
    const char *a = "The spring is real. Go and get it.", *b = touch ? "Any button starts." : "Any key starts.";
    wordmark(x + (cw - 36 * p) / 2, y + ch / 2 - 9 * p, p);
    jt_text_draw(&win, JT_FACE_BODY, x + (cw - jt_text_width(JT_FACE_BODY, a)) / 2, y + ch / 2 + 2, HINT, a);
    jt_text_draw(&win, JT_FACE_BODY, x + (cw - jt_text_width(JT_FACE_BODY, b)) / 2, y + ch / 2 + 10 + lh, CLAY, b);
}

static void draw(void) {
    follow();
    rect(0, HUD, (int)win.width, (int)win.height - HUD, DARK);
    rect(ox, oy, vw * T / AR_T, vh * T / AR_T, SKY[ar.room]);
    scenery();
    tiles();
    dressing();
    mobs();
    wren();
    hud();
    if (title) title_card();
    else if (ar.talk) card(ar.talk[ar.line], ar.talk[ar.line + 1] ? (wrist ? "tap: next" : touch ? "down: next" : "space: next") : wrist ? "tap: close" : touch ? "down: close" : "space: close");
    else if (ar.beaten) card("Dry Creek has water again, and Wren still carries it, a cup at a time.", wrist ? "Tap to play again." : touch ? "Thanks for playing. Swing plays again." : "Thanks for playing. Space plays again.");
    dirty = 0;
}

static char last[160] JT_DATA = {0};
static void report(int with_mobs) {   /* the state line when it changed (always with the mobs line after an n) */
    char b[160]; int n = ar_state(b), same = 1;
    for (int i = 0; i <= n; i++) if (b[i] != last[i]) { same = 0; break; }
    if (!same || with_mobs) { jt_write(1, b, (unsigned)n); for (int i = 0; i <= n; i++) last[i] = b[i]; }
    if (with_mobs) { char m[400]; n = ar_mobs(m, sizeof m); jt_write(1, m, (unsigned)n); }
}

/* The game's two moves, shared by the ring-3 loop below and the web build: a key, and the clock reaching tick t. */
static unsigned last_t JT_DATA = 0, drawn JT_DATA = 0;
static void press(int k, unsigned t) {
#if !defined(__wasm__) && !defined(MIRAGE_EMBED)
    if (k == '`') { say("mirage: crashing on purpose\n"); *(volatile unsigned *)0 = 1; }   /* ring3crash-all-check: the OS reaps it */
#endif
    if (title && k != '.') { title = 0; draw(); return; }   /* the first key just starts */
    title = 0;
    if (k == '.') { stepping = !stepping; say(stepping ? "mirage: step on\n" : "mirage: step off\n"); last_t = t; }
    else if (k == 'n' && stepping) { for (int i = 0; i < 5; i++) ar_step(); report(1); }
    else if (k == ' ' && ar.beaten && !ar.talk) { ar_reset(); say("mirage: again\n"); }
    else ar_key(k);
    draw();
}
static int clock(unsigned t) {   /* 1 when a frame was drawn */
    if (!stepping && !title && t != last_t) {
        unsigned n = t - last_t; if (n > 5) n = 5;
        while (n--) ar_step();
        last_t = t; dirty = 1;
        report(0);
    }
    if (dirty && t - drawn >= 3) { draw(); drawn = t; return 1; }
    return 0;
}

#if defined(__wasm__) || defined(MIRAGE_EMBED)
/* The web build (the landing at mirage.jaybulb.com) and the iPhone and Mac apps (MIRAGE_EMBED): the host owns the loop
   and calls these; the picture is webfb, 0x00RRGGBB a pixel. */
#if defined(__wasm__)
#define MIRAGE_EXPORT(name) __attribute__((export_name(name)))
#else
#define MIRAGE_EXPORT(name)
#endif
static unsigned webfb[1280 * 720];
MIRAGE_EXPORT("mirage_start") unsigned *mirage_start(int w, int h) {
    if (w * h > 1280 * 720) { w = 1280; h = 720; }
    win.width = (unsigned)w; win.height = (unsigned)h; win.pitch = (unsigned)w * 4; win.pixels = webfb;
    ar_reset(); layout(); draw();
    return webfb;
}
MIRAGE_EXPORT("mirage_resize") void mirage_resize(int w, int h) {   /* a new picture size (the phone turned); the game goes on */
    if (w * h > 1280 * 720) { w = 1280; h = 720; }
    win.width = (unsigned)w; win.height = (unsigned)h; win.pitch = (unsigned)w * 4;
    layout(); draw();
}
MIRAGE_EXPORT("mirage_touch") void mirage_touch(void) { touch = 1; draw(); }   /* a touch screen: no keyboard hints */
MIRAGE_EXPORT("mirage_key") void mirage_key(int k, unsigned t) { press(k, t); }
MIRAGE_EXPORT("mirage_release") void mirage_release(void) { ar_release(); }   /* the walk key came up */
MIRAGE_EXPORT("mirage_tick") int mirage_tick(unsigned t) { return clock(t); }
#ifdef MIRAGE_EMBED
void mirage_wrist(void) { wrist = touch = 1; layout(); draw(); }   /* the Watch */
void mirage_tap(unsigned t) {   /* one finger: talk if someone is there, else swing (or start, or turn the page) */
    if (!title && !ar.talk && !ar.beaten) { press('s', t); if (ar.talk) return; }
    press(' ', t);
}
#endif
#else
__attribute__((section(".text.start"), used))
void _start(int argc, char **argv) {
    (void)argc; (void)argv;
    if (jt_window_open_hires(&win) != 0 || !win.pixels) { say("mirage: no window\n"); jt_exit(1); }
    {   char line[48]; int l = 0;
        for (const char *p = "mirage: ring-3 window "; *p; p++) line[l++] = *p;
        l += utoa10(win.width, line + l); line[l++] = 'x';
        l += utoa10(win.height, line + l); line[l++] = '\n';
        jt_write(1, line, (unsigned)l);
    }
    ar_reset();
    layout(); draw();
    say("mirage: ready\n");
    report(1);
    unsigned flags = JT_POLL_PRESENT;
    last_t = drawn = now();
    for (;;) {
        struct jt_event ev;
        int r = jt_window_poll(&ev, flags);
        if (r == 1 && jt_window_resized(&ev, &win)) { layout(); draw(); flags = JT_POLL_PRESENT; continue; }
        flags = 0;
        if (r == 1) {
            if (ev.kind != JT_EV_KEY) continue;
            if (ev.a == JT_KEY_ESC) break;
            press(ev.a, now()); flags = JT_POLL_PRESENT;
            continue;
        }
        if (r != -11 /* -EAGAIN */) break;
        if (clock(now())) flags = JT_POLL_PRESENT;
        else jt_sched_yield();
    }
    say("mirage: closed\n");
    jt_exit(0);
}
#endif
