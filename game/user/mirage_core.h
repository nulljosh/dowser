/* mirage_core.h: the world of Mirage, a side-on desert platformer, with no system calls, so the host can play it too
 * (tools/checks/mirage-core-check.py). user/mirage.c draws it and feeds it keys. Everything is ours: the town, the
 * story, the rooms and the pixel art.
 *
 * The story: the spring on the mesa above the town of Dry Creek has gone quiet and the creek is dry. Wren, who carries the town's
 * water, gets Elder Pina's walking staff and goes east through Red Canyon, up the Cholla Caves (where the salt gate's
 * key lies) and over the Salt Flats to the mesa. The Dust King sits on the spring: the dust of the channels the town
 * stopped tending. Beat him and the water runs again, and Tico's family stays.
 *
 * Five rooms of 40 by 20 tiles, 16 pixels a tile, positions in 1/16 pixel. One step is one kernel tick (100 a
 * second). The keyboard sends presses only (no releases), so a walk key walks for a while and each repeat keeps it
 * going; the other way or s stops. The includer defines AR_SAY(s) for the event lines ("mirage: got key") and
 * AR_DATA for statics that must sit in .data (an i386 flat binary has no zeroed .bss). Keep stack use small: an i386
 * ring-3 program has one 4 KB stack. */
#ifndef MIRAGE_CORE_H
#define MIRAGE_CORE_H

#define AR_W 40
#define AR_H 20
#define AR_T 16
#define AR_FP 16
#define AR_ROOMS 5
#define AR_HP 5
#define AR_MOBS 24

#define AR_SPEED 24       /* 1.5 px a step */
#define AR_GRAV 4
#define AR_JUMP 86        /* about 59 px high, so a ledge three tiles up is in reach */
#define AR_FALL 96
#define AR_TAP 30         /* steps one walk press lasts; a held key repeats before it runs out */
#define AR_HOLD 12        /* what a repeat tops it up to */

/* '#' rock, '=' ledge (both solid), '^' cholla spines (hurt), '|' the salt gate (solid until opened with the key),
   'W' the spring (dry stone until the end). Things: 'P' Wren, 'N' Elder Pina, 't' Tico, 's' a sign, 'S' a scorpion,
   'B' a bat, 'D' the Dust King, 'k' the key, 'h' a prickly pear (a heart back). */
static const char AR_MAP[AR_ROOMS][AR_H][AR_W + 1] = {
  { /* 0 Dry Creek, the town */
    "#.......................................",
    "#.......................................",
    "#.......................................",
    "#.......................................",
    "#.......................................",
    "#.......................................",
    "#.......................................",
    "#.......................................",
    "#.......................................",
    "#.......................................",
    "#.......................................",
    "#.......................................",
    "#.......................................",
    "#.......................................",
    "#.......................................",
    "#.......................................",
    "#..........................===..........",
    "#.......................................",
    "#.P.s.....N.............t...............",
    "########################################",
  },
  { /* 1 Red Canyon */
    "........................................",
    "........................................",
    "........................................",
    "........................................",
    "........................................",
    "........................................",
    "........................................",
    "........................................",
    "........................................",
    "........................................",
    "........................................",
    "........................................",
    "........................................",
    "........................................",
    "........................................",
    "......................h.................",
    "....................=====...............",
    "............##..........................",
    "...s.......####.....S..........S........",
    "##########.#####.###########...#########",
  },
  { /* 2 the Cholla Caves: the key is up the ledges */
    "########################################",
    "##.....................................#",
    "##.....................................#",
    "##.k..........B........................#",
    "##====================.................#",
    "##.....................................#",
    "##.....................................#",
    "##.....................======..........#",
    "##.....................................#",
    "##.....................................#",
    "##............................======...#",
    "##.....................................#",
    "##...............B.....................#",
    "##.....................======..........#",
    "##.....................................#",
    "##.....................................#",
    "##............................======...#",
    "........................................",
    "...s....^^^.......^^....................",
    "########################################",
  },
  { /* 3 the Salt Flats and the gate */
    "..............................#.........",
    "..............................#.........",
    "..............................#.........",
    "..............................#.........",
    "..............................#.........",
    "..............................#.........",
    "..............................#.........",
    "..............................#.........",
    "..............................#.........",
    "..............................#.........",
    "..............................#.........",
    "..............................#.........",
    "..............................#.........",
    "......................B.......#.........",
    "............B.................#.........",
    "..............................|.........",
    ".................h............|.........",
    "................===...........|.........",
    "......S.................s.....|....S....",
    "########################################",
  },
  { /* 4 the Mesa: the Dust King on the spring */
    ".......................................#",
    ".......................................#",
    ".......................................#",
    ".......................................#",
    ".......................................#",
    ".......................................#",
    ".......................................#",
    ".......................................#",
    ".......................................#",
    ".......................................#",
    ".......................................#",
    ".......................................#",
    ".......................................#",
    "................................WWWW...#",
    "...............................######..#",
    ".......................................#",
    ".......................................#",
    "............................D..........#",
    ".......................................#",
    "########################################",
  },
};
static const char *const AR_ROOM_NAME[AR_ROOMS] = {"Dry Creek", "Red Canyon", "Cholla Caves", "Salt Flats", "The Mesa"};

/* The story, a line at a time. A script ends at a NULL. "Name: " starts a spoken line; the app sets the name in bold. */
static const char *const AR_INTRO[] = {
    "Forty days ago the spring on the mesa went quiet.",
    "The creek through town is cracked mud now, and the wells taste of sand.",
    "Wren carries the town's water. There is none left to carry.", 0};
static const char *const AR_PINA[] = {
    "Pina: Wren. Good. Stand there, you'll want to be standing.",
    "Pina: My grandmother told me about the Dust King. He sleeps in wet years.",
    "Pina: In dry ones he wakes up hungry. He's sitting on our spring.",
    "Pina: Take my staff. It walked me up that mesa twice. Space swings it.",
    "Pina: East through the canyon, up through the caves, across the salt.", 0};
static const char *const AR_PINA2[] = {"Pina: Go on. We'll keep a cup out for you.", 0};
static const char *const AR_WAIT[] = {"Pina: Wren! Not empty-handed. Come and talk to me first.", 0};
static const char *const AR_TICO[] = {
    "Tico: Mom's packing the cart. We leave for the coast if the water doesn't come.",
    "Tico: Grandpa says the salt gate's key fell in the cholla caves. Way up high.", 0};
static const char *const AR_SIGN0[] = {"DRY CREEK. Pop. 41 and falling. The name used to be a joke.", 0};
static const char *const AR_SIGN1[] = {"RED CANYON. Mind the drops. Mind the scorpions more.", 0};
static const char *const AR_SIGN2[] = {"CHOLLA CAVES. The spines remember you.", 0};
static const char *const AR_SIGN3[] = {"THE SALT GATE. Built to keep the cattle in. Locked.", 0};
static const char *const AR_SIGN3K[] = {"THE SALT GATE. The key in your pocket is warm.", 0};
static const char *const AR_KING[] = {
    "Dust King: A courier. With a stick. Dry Creek has earned its name.",
    "Dust King: You let the channels fill with sand. You stopped climbing up here.",
    "Dust King: So I came instead. The water is mine now.", 0};
static const char *const AR_END[] = {
    "The Dust King comes apart grain by grain and blows off the rim.",
    "Underneath, the spring coughs once, then runs clear.",
    "Far below, in Dry Creek, Tico's mother starts unpacking the cart.", 0};

enum { AR_NONE, AR_PINA_K, AR_TICO_K, AR_SIGN_K, AR_SCORP, AR_BAT, AR_KING_K, AR_KEY, AR_PEAR };
struct ar_mob { signed char kind, room, face, hit; short hp, hurt, t, x0; int x, y, vx, vy; };
struct ar_world {
    int room, x, y, vx, vy, face, ground, walk, walk_t, jump_t, hp, inv, kb_t, swing, swings;
    int staff, key, gate, king_awake, king_dead, beaten, deaths, steps, spawn_x, spawn_y;
    const char *const *talk; int line, after;   /* the open script, its line, what closing it does */
    struct ar_mob mob[AR_MOBS]; int nmob;
};
static struct ar_world ar AR_DATA = {0};

#ifndef AR_SAY
#define AR_SAY(s) ((void)0)
/* The living things in Wren's room, one line: "mirage: mobs" then " L X Y HP" each, L the map letter */
static int ar_mobs(char *b, int cap) {
    static const char let[] = ".NtsSBDkh";
    int n = 0;
    for (const char *p = "mirage: mobs"; *p; p++) b[n++] = *p;
    for (int i = 0; i < ar.nmob && n < cap - 24; i++) {
        const struct ar_mob *m = &ar.mob[i];
        if (m->room != ar.room || m->hp <= 0) continue;
        int v[3] = {ar_fl(m->x), ar_fl(m->y), m->hp};
        b[n++] = ' '; b[n++] = let[(int)m->kind];
        for (int j = 0; j < 3; j++) {
            int x = v[j]; b[n++] = ' ';
            if (x < 0) { b[n++] = '-'; x = -x; }
            char t[12]; int k = 0; do { t[k++] = (char)('0' + x % 10); x /= 10; } while (x);
            while (k) b[n++] = t[--k];
        }
    }
    b[n++] = '\n'; b[n] = 0;
    return n;
}

#endif

static int ar_fl(int v) { return v >= 0 ? v / AR_FP : -((-v + AR_FP - 1) / AR_FP); }   /* subpixels to pixels, rounding down */
static int ar_td(int px) { return px >= 0 ? px / AR_T : -((-px + AR_T - 1) / AR_T); }   /* pixels to a tile, rounding down */
static char ar_tile(int room, int tx, int ty) {
    if (ty < 0) return '.';
    if (ty >= AR_H) return '.';
    if (tx < 0) return room == 0 ? '#' : '.';               /* the town's west wall; elsewhere the way back */
    if (tx >= AR_W) return room == AR_ROOMS - 1 ? '#' : '.';
    return AR_MAP[room][ty][tx];
}
static int ar_solid(int room, int tx, int ty) {
    char c = ar_tile(room, tx, ty);
    return c == '#' || c == '=' || (c == '|' && !ar.gate);
}
/* 1 when a w by h box at pixel x, y overlaps a solid tile, 2 when it touches spines and nothing solid */
static int ar_box(int room, int x, int y, int w, int h) {
    int sp = 0;
    for (int ty = ar_td(y); ty <= ar_td(y + h - 1); ty++)
        for (int tx = ar_td(x); tx <= ar_td(x + w - 1); tx++) {
            if (ar_solid(room, tx, ty)) return 1;
            if (ar_tile(room, tx, ty) == '^') sp = 1;
        }
    return sp ? 2 : 0;
}
/* Wren's box is 10 by 15 inside her 16 by 16 sprite */
#define AR_PX 3
#define AR_PY 1
#define AR_PW 10
#define AR_PH 15
static int ar_hits(int px, int py) { return ar_box(ar.room, px + AR_PX, py + AR_PY, AR_PW, AR_PH) == 1; }

static void ar_say_num(const char *pfx, int v) {   /* "mirage: <pfx> <v>\n" */
    char b[64]; int n = 0;
    for (const char *p = "mirage: "; *p; p++) b[n++] = *p;
    for (const char *p = pfx; *p && n < 48; p++) b[n++] = *p;
    b[n++] = ' ';
    if (v < 0) { b[n++] = '-'; v = -v; }
    char t[12]; int k = 0; do { t[k++] = (char)('0' + v % 10); v /= 10; } while (v);
    while (k) b[n++] = t[--k];
    b[n++] = '\n'; b[n] = 0;
    AR_SAY(b);
}

static void ar_open(const char *const *s, int after) { ar.talk = s; ar.line = 0; ar.after = after; ar.walk_t = 0; }

static void ar_reset(void) {
    struct ar_world *w = &ar;
    char *p = (char *)w; for (unsigned i = 0; i < sizeof *w; i++) p[i] = 0;
    w->hp = AR_HP; w->face = 1;
    for (int r = 0; r < AR_ROOMS; r++)
        for (int ty = 0; ty < AR_H; ty++)
            for (int tx = 0; tx < AR_W; tx++) {
                char c = AR_MAP[r][ty][tx];
                if (c == 'P') { w->room = r; w->x = w->spawn_x = tx * AR_T * AR_FP; w->y = w->spawn_y = ty * AR_T * AR_FP; continue; }
                int k = c == 'N' ? AR_PINA_K : c == 't' ? AR_TICO_K : c == 's' ? AR_SIGN_K : c == 'S' ? AR_SCORP : c == 'B' ? AR_BAT
                      : c == 'D' ? AR_KING_K : c == 'k' ? AR_KEY : c == 'h' ? AR_PEAR : AR_NONE;
                if (k == AR_NONE || w->nmob >= AR_MOBS) continue;
                struct ar_mob *m = &w->mob[w->nmob++];
                m->kind = (signed char)k; m->room = (signed char)r; m->face = -1;
                m->x = tx * AR_T * AR_FP; m->y = ty * AR_T * AR_FP; m->x0 = (short)(tx * AR_T);
                m->hp = (short)(k == AR_SCORP ? 2 : k == AR_BAT ? 1 : k == AR_KING_K ? 8 : 1);
            }
    ar_open(AR_INTRO, 0);
}

/* A mob's box in pixels: the Dust King is 32 by 32, the rest 16 by 16 less a margin */
static void ar_mob_box(const struct ar_mob *m, int *x, int *y, int *w, int *h) {
    int s = m->kind == AR_KING_K ? 32 : 16, in = m->kind == AR_KING_K ? 2 : 3;
    *x = ar_fl(m->x) + in; *y = ar_fl(m->y) + (m->kind == AR_SCORP ? 7 : in); *w = s - 2 * in; *h = s - (m->kind == AR_SCORP ? 7 : in) - in;
}
static int ar_overlap(int ax, int ay, int aw, int ah, int bx, int by, int bw, int bh) {
    return ax < bx + bw && bx < ax + aw && ay < by + bh && by < ay + ah;
}

static void ar_hurt(int from_x) {   /* one heart, a knock away from from_x, a moment of blinking */
    if (ar.inv || ar.beaten) return;
    ar.hp--; ar.inv = 90; ar.kb_t = 12; ar.vy = -40; ar.ground = 0;
    ar.face = ar_fl(ar.x) + 8 < from_x ? 1 : -1;   /* knocked back means facing the hit */
    ar_say_num("hurt", ar.hp);
    if (ar.hp <= 0) {
        AR_SAY("mirage: down\n");
        ar.deaths++; ar.hp = AR_HP; ar.x = ar.spawn_x; ar.y = ar.spawn_y; ar.vx = ar.vy = 0; ar.kb_t = 0;
        for (int i = 0; i < ar.nmob; i++) if (ar.mob[i].kind == AR_KING_K && ar.mob[i].hp > 0) { ar.mob[i].hp = 8; ar.mob[i].x = ar.mob[i].x0 * AR_FP; }
    }
}

static void ar_enter(int room, int x) {   /* walk into the next room at its edge, at the same height */
    ar.room = room; ar.x = x;
    /* a jump can carry her in above the mouth of a cave, inside its wall: bring her down to the opening */
    while (ar_hits(ar_fl(ar.x), ar_fl(ar.y)) && ar.y < AR_H * AR_T * AR_FP) { ar.y = (ar_fl(ar.y) + 1) * AR_FP; ar.vy = 0; }
    ar.spawn_x = ar.x; ar.spawn_y = ar.y;
    ar_say_num("room", room);
    if (room == AR_ROOMS - 1 && !ar.king_awake) ar_open(AR_KING, 3);
}

/* Moves a box (pixel offset ox, oy, size w, h, in the world at subpixel x, y) by vx, vy, stopping at solid tiles.
   Returns bit 1 when x was stopped, bit 2 when y was. */
static int ar_move(int room, int *x, int *y, int vx, int vy, int ox, int oy, int w, int h) {
    int r = 0, nx = *x + vx;
    if (ar_box(room, ar_fl(nx) + ox, ar_fl(*y) + oy, w, h) == 1) {
        int p = ar_fl(*x), d = vx > 0 ? 1 : -1;
        for (int i = 0; i < 4 && ar_box(room, p + d + ox, ar_fl(*y) + oy, w, h) != 1; i++) p += d;
        nx = p * AR_FP; r |= 1;
    }
    *x = nx;
    int ny = *y + vy;
    if (ar_box(room, ar_fl(*x) + ox, ar_fl(ny) + oy, w, h) == 1) {
        int p = ar_fl(*y), d = vy > 0 ? 1 : -1;
        for (int i = 0; i < 8 && ar_box(room, ar_fl(*x) + ox, p + d + oy, w, h) != 1; i++) p += d;
        ny = p * AR_FP; r |= 2;
    }
    *y = ny;
    return r;
}

static void ar_mobs_step(void) {
    int px = ar_fl(ar.x) + AR_PX, py = ar_fl(ar.y) + AR_PY;
    int sx = ar.face > 0 ? ar_fl(ar.x) + 13 : ar_fl(ar.x) - 13, sy = ar_fl(ar.y) + 2;   /* the staff's reach */
    int swinging = ar.swing >= 4 && ar.swing <= 12;
    for (int i = 0; i < ar.nmob; i++) {
        struct ar_mob *m = &ar.mob[i];
        if (m->room != ar.room || m->hp <= 0) continue;
        if (m->hurt) m->hurt--;
        m->t++;
        if (m->kind == AR_SCORP) {   /* walks its floor, turns at a wall or an edge */
            int fx = ar_fl(m->x) + (m->face > 0 ? 16 : -1), fy = ar_fl(m->y);
            if (ar_solid(ar.room, ar_td(fx), ar_td(fy)) || !ar_solid(ar.room, ar_td(fx), ar_td(fy) + 1)) m->face = (signed char)-m->face;
            else if (!m->hurt) m->x += m->face * 8;
        } else if (m->kind == AR_BAT) {   /* back and forth over three tiles each way, bobbing */
            int ph = m->t % 192, off = ph < 96 ? ph - 48 : 144 - ph;
            int bob = (m->t / 6) % 8; bob = bob < 4 ? bob : 8 - bob;
            m->face = (signed char)(ph < 96 ? 1 : -1);
            m->x = (m->x0 + off) * AR_FP; m->y = (m->y - (m->y % (AR_T * AR_FP))) + bob * 2 * AR_FP;
        } else if (m->kind == AR_KING_K && ar.king_awake) {   /* walks at you, hops every so often */
            int kx = ar_fl(m->x) + 16, dir = px + 5 < kx ? -1 : 1;
            m->face = (signed char)dir;
            m->vy += AR_GRAV; if (m->vy > AR_FALL) m->vy = AR_FALL;
            if (m->t % 140 == 0) m->vy = -70;
            int st = ar_move(ar.room, &m->x, &m->y, m->hurt ? -dir * 16 : dir * 10, m->vy, 2, 2, 28, 30);
            if (st & 2) m->vy = 0;
            if (m->x < 0) m->x = 0;   /* his room is open to the west: knocked out of it he would fall for good */
        }
        int bx, by, bw, bh; ar_mob_box(m, &bx, &by, &bw, &bh);
        int hostile = m->kind == AR_SCORP || m->kind == AR_BAT || (m->kind == AR_KING_K && ar.king_awake);
        if (hostile && swinging && m->hit != (signed char)(ar.swings & 127) && !m->hurt && ar_overlap(sx, sy, 16, 12, bx, by, bw, bh)) {
            m->hit = (signed char)(ar.swings & 127); m->hp--; m->hurt = m->kind == AR_KING_K ? 40 : 20;
            if (m->kind != AR_KING_K) m->x += (ar.face > 0 ? 6 : -6) * AR_FP;
            ar_say_num(m->kind == AR_SCORP ? "hit scorpion" : m->kind == AR_BAT ? "hit bat" : "hit king", m->hp);
            if (m->kind == AR_KING_K && m->hp <= 0) { ar.king_dead = 1; AR_SAY("mirage: king down\n"); ar_open(AR_END, 4); }
            continue;
        }
        if (!ar_overlap(px, py, AR_PW, AR_PH, bx, by, bw, bh)) continue;
        if (hostile) ar_hurt(bx + bw / 2);
        else if (m->kind == AR_KEY) { m->hp = 0; ar.key = 1; AR_SAY("mirage: got key\n"); }
        else if (m->kind == AR_PEAR) { m->hp = 0; if (ar.hp < AR_HP) ar.hp++; ar_say_num("pear", ar.hp); }
    }
}

/* s near someone or a sign: the one within reach talks */
static void ar_talk(void) {
    int px = ar_fl(ar.x) + 8;
    for (int i = 0; i < ar.nmob; i++) {
        struct ar_mob *m = &ar.mob[i];
        if (m->room != ar.room || (m->kind != AR_PINA_K && m->kind != AR_TICO_K && m->kind != AR_SIGN_K)) continue;
        int d = ar_fl(m->x) + 8 - px; if (d < 0) d = -d;
        if (d > 20 || ar_fl(m->y) / AR_T != (ar_fl(ar.y) + 8) / AR_T) continue;
        if (m->kind == AR_PINA_K) { AR_SAY("mirage: talk pina\n"); ar_open(ar.staff ? AR_PINA2 : AR_PINA, ar.staff ? 0 : 1); }
        else if (m->kind == AR_TICO_K) { AR_SAY("mirage: talk tico\n"); ar_open(AR_TICO, 0); }
        else { AR_SAY("mirage: read sign\n"); ar_open(ar.room == 0 ? AR_SIGN0 : ar.room == 1 ? AR_SIGN1 : ar.room == 2 ? AR_SIGN2 : ar.key ? AR_SIGN3K : AR_SIGN3, 0); }
        return;
    }
}

static void ar_close(void) {   /* the last line of a script was read */
    int a = ar.after; ar.talk = 0;
    if (a == 1) { ar.staff = 1; AR_SAY("mirage: got staff\n"); }
    if (a == 3) { ar.king_awake = 1; AR_SAY("mirage: king wakes\n"); }
    if (a == 4) { ar.beaten = 1; AR_SAY("mirage: beaten\n"); }
}

/* A key press. Codes are user/jtsys.h's: 256 Up, 257 Down, 258 Enter, 261 Left, 262 Right. */
static void ar_key(int k) {
    if (ar.talk) {
        if (k == ' ' || k == 's' || k == 258 || k == 257) {
            if (!ar.talk[++ar.line]) ar_close();
        }
        return;
    }
    if (ar.beaten) return;
    if (k == 261 || k == 'a') { if (ar.walk < 0 && ar.walk_t) { if (ar.walk_t < AR_HOLD) ar.walk_t = AR_HOLD; } else { ar.walk = -1; ar.walk_t = AR_TAP; } ar.face = -1; }
    else if (k == 262 || k == 'd') { if (ar.walk > 0 && ar.walk_t) { if (ar.walk_t < AR_HOLD) ar.walk_t = AR_HOLD; } else { ar.walk = 1; ar.walk_t = AR_TAP; } ar.face = 1; }
    else if (k == 256 || k == 'w') ar.jump_t = 6;   /* a press just before landing still jumps */
    else if (k == 257 || k == 's' || k == 258) { ar.walk_t = 0; ar_talk(); }
    else if (k == ' ' && ar.staff && !ar.swing) { ar.swing = 16; ar.swings++; }
}

/* The host saw the walk key come up. Hosts that only see presses never call this and the walk runs out by itself. */
__attribute__((unused)) static void ar_release(void) { ar.walk_t = 0; }

static void ar_step(void) {
    if (ar.talk || ar.beaten) return;
    ar.steps++;
    if (ar.inv) ar.inv--;
    if (ar.swing) ar.swing--;
    if (ar.jump_t) ar.jump_t--;
    int vx = 0;
    if (ar.kb_t) { ar.kb_t--; vx = -ar.face * 28; }
    else if (ar.walk_t) { ar.walk_t--; vx = ar.walk * AR_SPEED; }
    if (ar.jump_t && ar.ground) { ar.vy = -AR_JUMP; ar.jump_t = 0; ar.ground = 0; }
    ar.vy += AR_GRAV; if (ar.vy > AR_FALL) ar.vy = AR_FALL;
    int st = ar_move(ar.room, &ar.x, &ar.y, vx, ar.vy, AR_PX, AR_PY, AR_PW, AR_PH);
    if (st & 2) ar.vy = 0;
    ar.ground = ar_hits(ar_fl(ar.x), ar_fl(ar.y) + 1);
    /* the gate opens to the key the moment Wren leans on it */
    if (!ar.gate && ar.key && ar.room == 3 && ar_tile(3, (ar_fl(ar.x) + AR_PX + AR_PW + 1) / AR_T, (ar_fl(ar.y) + 8) / AR_T) == '|') { ar.gate = 1; AR_SAY("mirage: gate open\n"); }
    if (ar_box(ar.room, ar_fl(ar.x) + AR_PX, ar_fl(ar.y) + AR_PY, AR_PW, AR_PH) == 2) ar_hurt(ar_fl(ar.x) + 8 + (ar.face > 0 ? 8 : -8));
    int cx = ar_fl(ar.x) + 8;
    if (cx >= AR_W * AR_T && ar.room == 0 && !ar.staff) {   /* nobody can beat the Dust King without the staff, so nobody walks there without it */
        ar.x = (AR_W * AR_T - 24) * AR_FP; ar.face = -1; ar_open(AR_WAIT, 0);
    } else if (cx >= AR_W * AR_T && ar.room < AR_ROOMS - 1) ar_enter(ar.room + 1, (-8 + 1) * AR_FP);
    else if (cx < 0 && ar.room > 0) ar_enter(ar.room - 1, (AR_W * AR_T - 9) * AR_FP);
    if (ar_fl(ar.y) > AR_H * AR_T + 16) {   /* fell out of the bottom: a heart, back to where the room began */
        AR_SAY("mirage: fell\n");
        ar.x = ar.spawn_x; ar.y = ar.spawn_y; ar.vy = 0; ar.inv = 0; ar_hurt(cx);
        ar.x = ar.spawn_x; ar.y = ar.spawn_y; ar.kb_t = 0; ar.vy = 0;
    }
    ar_mobs_step();
}

/* One line of state for Surf and the checks: "mirage: at ROOM X Y hp HP staff S key K gate G king KHP talk T beaten B
   ground G". X and Y are the top left of Wren's 16 by 16 sprite in room pixels. */
static int ar_state(char *b) {
    int n = 0, khp = 0;
    for (int i = 0; i < ar.nmob; i++) if (ar.mob[i].kind == AR_KING_K) khp = ar.mob[i].hp;
    int v[11] = {ar.room, ar_fl(ar.x), ar_fl(ar.y), ar.hp, ar.staff, ar.key, ar.gate, khp, ar.talk ? 1 : 0, ar.beaten, ar.ground};
    static const char *const lab[11] = {"at", "", "", "hp", "staff", "key", "gate", "king", "talk", "beaten", "ground"};
    for (const char *p = "mirage:"; *p; p++) b[n++] = *p;
    for (int i = 0; i < 11; i++) {
        b[n++] = ' ';
        for (const char *p = lab[i]; *p; p++) b[n++] = *p;
        if (*lab[i]) b[n++] = ' ';
        int x = v[i]; if (x < 0) { b[n++] = '-'; x = -x; }
        char t[12]; int k = 0; do { t[k++] = (char)('0' + x % 10); x /= 10; } while (x);
        while (k) b[n++] = t[--k];
    }
    b[n++] = '\n'; b[n] = 0;
    return n;
}

/* The living things in Wren's room, one line: "mirage: mobs" then " L X Y HP" each, L the map letter */
static int ar_mobs(char *b, int cap) {
    static const char let[] = ".NtsSBDkh";
    int n = 0;
    for (const char *p = "mirage: mobs"; *p; p++) b[n++] = *p;
    for (int i = 0; i < ar.nmob && n < cap - 24; i++) {
        const struct ar_mob *m = &ar.mob[i];
        if (m->room != ar.room || m->hp <= 0) continue;
        int v[3] = {ar_fl(m->x), ar_fl(m->y), m->hp};
        b[n++] = ' '; b[n++] = let[(int)m->kind];
        for (int j = 0; j < 3; j++) {
            int x = v[j]; b[n++] = ' ';
            if (x < 0) { b[n++] = '-'; x = -x; }
            char t[12]; int k = 0; do { t[k++] = (char)('0' + x % 10); x /= 10; } while (x);
            while (k) b[n++] = t[--k];
        }
    }
    b[n++] = '\n'; b[n] = 0;
    return n;
}

#endif
