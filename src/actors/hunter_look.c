// actors/hunter_look.c: how your Hunter looks (head, face, hair, colours, build); loads looks.bin
// ---- looks.bin ("BBL1", made by tools/convert_looks.py): the second head, two more hair styles (each also cut to fit under a hat) and the
// untinted textures. Its meshes are added to the Hunter as sections with flag 16 + 60 + part. Without the file he keeps the look of hunter.bin.
#define HAT_NONE 10      // g_att[0]: nothing on his head
#define LOOK_FLAG 60
enum { LP_HEAD2 = 1, LP_HAIR = 10 };      // part ids; hair style h: LP_HAIR + 2 * h, and one more for the version that goes under a hat (style 0 is in hunter.bin)
enum { LT_FACE, LT_FACE_OLD, LT_HAIR, LT_HEAD, LT_N };
#define N_SKIN 10
#define N_HCOL 10
typedef struct { int head, face, hair, hcol, skin, build, origin; char name[32]; } Look;      // name: up to 14 letters, UTF-8
static Look g_look;                       // all zeroes: the Hunter as he always was in this port
static int g_look_ok = 0;                 // looks.bin is there
static int g_look_edit = 0;               // title menu: change the look of a hunter that already exists
static struct { int w, h; uint8_t *px; } g_look_px[LT_N];
static const uint8_t SKIN_RGB[N_SKIN][3] = { { 225, 184, 158 }, { 255, 202, 165 }, { 255, 192, 143 }, { 250, 171, 148 }, { 219, 161, 114 }, { 165, 114, 93 }, { 158, 115, 79 }, { 143, 96, 75 }, { 132, 88, 56 }, { 118, 81, 56 } };      // 0 = this port's; the others are the original's presets
static const uint8_t HAIR_RGB[N_HCOL][3] = { { 108, 108, 108 }, { 40, 36, 36 }, { 66, 47, 36 }, { 98, 68, 46 }, { 116, 64, 40 }, { 146, 66, 34 }, { 178, 142, 86 }, { 152, 134, 106 }, { 208, 206, 200 }, { 84, 26, 28 } };
static const char *HCOL_N[N_HCOL] = { "ASH GREY", "BLACK", "DARK BROWN", "BROWN", "CHESTNUT", "RED", "BLOND", "SANDY", "WHITE", "BLOOD RED" };

static int look_part_vis(int part) {      // is this section of looks.bin drawn right now?
    if (part == LP_HEAD2) return g_look.head == 1;
    int style = (part - LP_HAIR) / 2, under_hat = (part - LP_HAIR) % 2;
    if (g_look.hair != style || g_att[0] == 2) return 0;      // the Crowfeather Hat hides all hair
    return under_hat == (g_att[0] != HAT_NONE);
}
static int look_hides(int sec) {          // a section of hunter.bin that the chosen look replaces: 2 the face, 3 the scarf over his mouth and the ears, 4 the hair
    if (CUR != &HUNT || !g_look_ok) return 0;
    return ((sec == 2 || sec == 3) && g_look.head == 1) || (sec == 4 && g_look.hair != 0);
}
static float hunter_width(void) { return CUR == &HUNT ? 1.0f + 0.03f * (float)g_look.build : 1.0f; }

static uint8_t tint8(float v) { return v > 255.0f ? 255 : (uint8_t)v; }
static void look_tex(int src, int dst) {      // texture src of looks.bin in the chosen colours -> the Hunter's texture dst
    const uint8_t *s = g_look_px[src].px, *skin = SKIN_RGB[g_look.skin], *hair = HAIR_RGB[g_look.hcol]; size_t n = (size_t)g_look_px[src].w * g_look_px[src].h;
    if (!s || dst < 0 || (uint32_t)dst >= HUNT.nT) return;
    uint8_t *o = malloc(n * 4); if (!o) return;
    for (size_t i = 0; i < n; i++, s += 4) {
        uint8_t *q = o + i * 4; q[3] = s[3] == 254 ? 255 : s[3];
        for (int c = 0; c < 3; c++) {
            if (src == LT_FACE || src == LT_FACE_OLD) q[c] = tint8(s[c] * skin[c] / 99.2f);      // (99.2: the texture's average grey)
            else if (src == LT_HAIR) q[c] = tint8(s[c] * hair[c] / 108.0f);
            else if (s[3] == 254) q[c] = tint8((float)s[c] * skin[c] / SKIN_RGB[0][c]);
            else q[c] = s[c];
        }
    }
    tex_upload(HUNT.tex[dst], g_look_px[src].w, g_look_px[src].h, o); free(o);
}
static int g_look_t0 = 0;                 // the first of the two textures (face, hair) that belong to the parts of looks.bin
static void look_apply(void) {            // call after changing g_look
    if (!g_look_ok) return;
    look_tex(g_look.face ? LT_FACE_OLD : LT_FACE, HUNT.sec[2].tex); look_tex(g_look.face ? LT_FACE_OLD : LT_FACE, g_look_t0);
    look_tex(LT_HAIR, HUNT.sec[4].tex); look_tex(LT_HAIR, g_look_t0 + 1);
    look_tex(LT_HEAD, HUNT.sec[3].tex);
}
static int hunter_add_looks(const char *path) {      // returns the number of sections added
    FILE *f = fopen(path, "rb"); if (!f) return 0;
    fseek(f, 0, SEEK_END); long sz = ftell(f); fseek(f, 0, SEEK_SET);
    uint8_t *d = malloc(sz > 0 ? (size_t)sz : 1); int ok = d && fread(d, 1, (size_t)sz, f) == (size_t)sz; fclose(f);
    if (!ok || sz < 20 || memcmp(d, "BBL1", 4) || !HUNT.ok || HUNT.nS < 5 || CUR != &HUNT) { free(d); return 0; }
    uint32_t n[4]; memcpy(n, d + 4, sizeof n); const uint32_t nT = n[0], nS = n[1], nV = n[2], nI = n[3];
    size_t p = 20, tp[LT_N]; int tw[LT_N], th[LT_N];
    for (uint32_t i = 0; i < nT && nT == LT_N; i++) {
        if (p + 1 + d[p] + 4 > (size_t)sz) { free(d); return 0; }
        p += 1 + d[p]; uint16_t w, h; memcpy(&w, d + p, 2); memcpy(&h, d + p + 2, 2); p += 4; tp[i] = p; tw[i] = w; th[i] = h; p += (size_t)w * h * 4;
    }
    if (nT != LT_N || nS > 64 || nV > 20000 || nI > 60000 || H.nV + nV > 65535 || p + 12 * (size_t)nS + 24 * (size_t)nV + 2 * (size_t)nI > (size_t)sz) { free(d); return 0; }
    for (int i = 0; i < LT_N; i++) { g_look_px[i].w = tw[i]; g_look_px[i].h = th[i]; g_look_px[i].px = malloc((size_t)tw[i] * th[i] * 4); if (g_look_px[i].px) memcpy(g_look_px[i].px, d + tp[i], (size_t)tw[i] * th[i] * 4); }
    const uint32_t s0 = H.nS, v0 = H.nV, i0 = H.nI; g_look_t0 = (int)H.nT;
    H.tex = realloc(H.tex, (H.nT + 2) * sizeof(GLuint)); glGenTextures(2, H.tex + H.nT); H.nT += 2;
    H.sec = realloc(H.sec, (s0 + nS) * sizeof(HSection));
    for (uint32_t i = 0; i < nS; i++, p += 12) {
        uint32_t a[2]; uint16_t b[2]; memcpy(a, d + p, 8); memcpy(b, d + p + 8, 4);
        H.sec[s0 + i] = (HSection){ i0 + a[0], a[1], (uint16_t)(g_look_t0 + (b[0] == LT_HAIR)), (uint16_t)(16 + LOOK_FLAG + b[1]) };
    }
    H.rest = realloc(H.rest, (size_t)(v0 + nV) * 5 * sizeof(float)); H.vb = realloc(H.vb, (size_t)(v0 + nV) * 4);
    for (uint32_t v = 0; v < nV; v++, p += 24) { memcpy(H.rest + (size_t)(v0 + v) * 5, d + p, 20); memcpy(H.vb + (size_t)(v0 + v) * 4, d + p + 20, 4); }
    H.idx = realloc(H.idx, (size_t)(i0 + nI) * 2);
    for (uint32_t i = 0; i < nI; i++, p += 2) { uint16_t x; memcpy(&x, d + p, 2); H.idx[i0 + i] = (uint16_t)(x + v0); }
    H.nS += nS; H.nV += nV; H.nI += nI; free(d);
    free(H.skinned); H.skinned = malloc((size_t)H.nV * 5 * sizeof(float)); memcpy(H.skinned, H.rest, (size_t)H.nV * 5 * sizeof(float));
    g_look_ok = 1; look_apply(); return (int)nS;
}

// ---- look.txt (look_2.txt, look_3.txt for the other slots): seven numbers, then the name on a line of its own
static int look_read(int slot, Look *L) {      // 0: this hunter has no such file (made before the character creator)
    memset(L, 0, sizeof *L);
    char p[96]; slot_file(p, sizeof p, "look", "txt", slot); FILE *f = fopen(p, "r"); if (!f) return 0;
    Look t; memset(&t, 0, sizeof t); char line[80] = "";
    int ok = fscanf(f, "%d %d %d %d %d %d %d ", &t.head, &t.face, &t.hair, &t.hcol, &t.skin, &t.build, &t.origin) == 7;
    if (ok && fgets(line, sizeof line, f)) { line[strcspn(line, "\r\n")] = 0; snprintf(t.name, sizeof t.name, "%.31s", line); }
    fclose(f);
    if (!ok || t.head < 0 || t.head > 1 || t.face < 0 || t.face > 1 || t.hair < 0 || t.hair > 2 || t.hcol < 0 || t.hcol >= N_HCOL || t.skin < 0 || t.skin >= N_SKIN || t.build < -3 || t.build > 3) return 0;
    *L = t; return 1;
}
static void look_save(void) {
    char p[96]; slot_file(p, sizeof p, "look", "txt", g_slot); FILE *f = fopen(p, "w"); if (!f) return;
    fprintf(f, "%d %d %d %d %d %d %d\n%s\n", g_look.head, g_look.face, g_look.hair, g_look.hcol, g_look.skin, g_look.build, g_look.origin, g_look.name); fclose(f);
}
static void look_delete(int slot) { char p[96]; slot_file(p, sizeof p, "look", "txt", slot); remove(p); }
