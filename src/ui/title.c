// ui/title.c: title menu, controls, credits
// ------------------------------------------------------------------ title screen: the artwork behind, the boot logo at the top, the menu under it
static GLuint g_title_tex; static int g_title_w, g_title_h;
static GLuint title_pic(const char *name, int *w, int *h) {      // u16 width, u16 height, then RGBA (same layout as logo.bin); 0 = no such file
    char p[64]; snprintf(p, sizeof p, "ux0:data/bbpsx/%s", name); FILE *f = fopen(p, "rb"); if (!f) { snprintf(p, sizeof p, "app0:%s", name); f = fopen(p, "rb"); } if (!f) return 0;
    uint16_t hd[2]; GLuint t = 0;
    if (fread(hd, 2, 2, f) == 2 && hd[0] > 0 && hd[1] > 0 && hd[0] <= 1024 && hd[1] <= 1024) {
        size_t n = (size_t)hd[0] * hd[1] * 4; uint8_t *px = malloc(n);
        if (px && fread(px, 1, n, f) == n) { *w = hd[0]; *h = hd[1]; glGenTextures(1, &t); tex_upload(t, *w, *h, px); glBindTexture(GL_TEXTURE_2D, t);
            glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR); glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR); glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE); glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE); }
        free(px);
    }
    fclose(f); return t;
}
static void title_load(void) { g_title_tex = title_pic("title.bin", &g_title_w, &g_title_h); }
static GLuint g_back_tex, g_shade_tex; static int g_back_w, g_back_h;      // menuback.bin (tools/make_menu_back.py): Yharnam at night, behind every page but the first
static void title_free(void) { if (g_title_tex) glDeleteTextures(1, &g_title_tex); if (g_back_tex) glDeleteTextures(1, &g_back_tex); if (g_shade_tex) glDeleteTextures(1, &g_shade_tex); g_title_tex = g_back_tex = g_shade_tex = 0; }
static void title_quad(GLuint tex, float x, float y, float w, float h, float a) {
    float v[8] = { x, y, x + w, y, x, y + h, x + w, y + h }, t[8] = { 0, 0, 1, 0, 0, 1, 1, 1 };
    glBindTexture(GL_TEXTURE_2D, tex); glColor4f(1, 1, 1, a); glVertexPointer(2, GL_FLOAT, 0, v); glTexCoordPointer(2, GL_FLOAT, 0, t); glDrawArrays(GL_TRIANGLE_STRIP, 0, 4);
}
static void ti_rect(float x, float y, float w, float h, float r, float g, float b, float a) { glDisable(GL_TEXTURE_2D); hud_rect(x, y, w, h, r, g, b, a); glEnable(GL_TEXTURE_2D); }

// ---- the look every page shares: title at the top left, rows on the left, the buttons in a dark band along the bottom
#define TI_X 40.0f
#define TI_BAND 48.0f
static float g_ti_hk;
static float ti_cap(void) { static const float K[3] = { 16.0f, 18.5f, 21.0f }; return K[g_txt_i]; }
static void ti_begin(int first, float fade) {      // first: the main page, with the game's own picture and logo
    g_nhit = 0;
    glClearColor(0, 0, 0, 1); glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
    glDisable(GL_DEPTH_TEST); glDisable(GL_FOG); glDisable(GL_ALPHA_TEST); glEnable(GL_TEXTURE_2D); glEnable(GL_BLEND); glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    glMatrixMode(GL_PROJECTION); glPushMatrix(); glLoadIdentity(); glOrthof(0, RES_W, RES_H, 0, -1, 1); glMatrixMode(GL_MODELVIEW); glPushMatrix(); glLoadIdentity();
    glBindBuffer(GL_ARRAY_BUFFER, 0); glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, 0); glEnableClientState(GL_VERTEX_ARRAY); glEnableClientState(GL_TEXTURE_COORD_ARRAY);
    g_ti_hk = hud_k; hud_k = 1.0f;
    const int own = first || !g_back_tex; const GLuint t = own ? g_title_tex : g_back_tex;
    if (t) { const float iw = own ? g_title_w : g_back_w, ih = own ? g_title_h : g_back_h, sc = fmaxf((float)RES_W / iw, (float)RES_H / ih), w = iw * sc, h = ih * sc; title_quad(t, (RES_W - w) * 0.5f, (RES_H - h) * 0.5f, w, h, fade); }
    if (own) {      // darker towards the rows (menuback.bin has this in the picture)
        if (!g_shade_tex) { uint8_t px[64 * 4]; for (int i = 0; i < 64; i++) { px[i * 4] = px[i * 4 + 1] = 5; px[i * 4 + 2] = 10; px[i * 4 + 3] = (uint8_t)(224.0f * powf(1.0f - i / 63.0f, 0.8f)); }
            glGenTextures(1, &g_shade_tex); tex_upload(g_shade_tex, 64, 1, px); glBindTexture(GL_TEXTURE_2D, g_shade_tex); glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR); glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR); glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE); glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE); }
        title_quad(g_shade_tex, 0, 0, 640.0f, (float)RES_H, fade); }
    if (own && !first) ti_rect(0, 0, (float)RES_W, (float)RES_H, 0, 0, 0, 0.5f * fade);
    if (first && g_spl_tex) {      // the logo (one with no transparency is blended so its black drops out)
        const float lh = 150.0f, lw = lh * g_spl_w / g_spl_h; if (!g_spl_hasa) glBlendFunc(GL_ONE, GL_ONE_MINUS_SRC_COLOR);
        title_quad(g_spl_tex, TI_X + 140.0f - lw * 0.5f, 10.0f, lw, lh, fade); glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    }
}
static float ti_text(const char *t, float x, float yc, float cap, int tone, float a) {      // vertically centred on yc; tone 0 grey, 1 picked, 2 gold, 3 dim, 4 warning
    static const float C[5][3] = { { 0.77f, 0.75f, 0.70f }, { 1.0f, 0.97f, 0.86f }, { 0.95f, 0.88f, 0.70f }, { 0.60f, 0.58f, 0.54f }, { 0.95f, 0.60f, 0.50f } };
    fb_run(t, x + 1.0f, yc - cap * 0.5f + 1.5f, cap, 0, 0, 0, 0.75f * a, 1); return fb_run(t, x, yc - cap * 0.5f, cap, C[tone][0], C[tone][1], C[tone][2], a, 1);
}
static float ti_width(const char *t, float cap) { return fb_run(t, 0, 0, cap, 0, 0, 0, 0, 0); }
static void ti_title(const char *t, float a) { char b[96]; mn_tc(t, b, sizeof b); ti_text(b, TI_X, 48.0f, fb_fit(b, 24.0f, 560.0f), 2, a); ti_rect(TI_X, 80.0f, 320.0f, 1.0f, 0.78f, 0.69f, 0.48f, 0.7f * a); }
static void ti_mark(float x, float y, float w, float h, float a) { ti_rect(x, y, w, h, 0.85f, 0.75f, 0.55f, 0.18f * a); ti_rect(x, y, 4.0f, h, 0.93f, 0.81f, 0.55f, a); }
enum { HIT_OK = 100, HIT_BACK };
static void ti_end(const char *ok, const char *back, float a) {      // the band: what X does (touching a row does the same) and the way back
    const float y = RES_H - TI_BAND, yc = RES_H - TI_BAND * 0.5f, cap = fminf(ts(12.0f), 17.0f); float x = TI_X; char t[64], b[80];
    ti_rect(0, y, (float)RES_W, TI_BAND, 0.015f, 0.015f, 0.03f, 0.84f * a); ti_rect(0, y, (float)RES_W, 1.0f, 0.78f, 0.69f, 0.48f, 0.45f * a);
    for (int k = 0; k < 2; k++) { const char *s = k ? back : ok; if (!s) continue;
        mn_tc(s, t, sizeof t); snprintf(b, sizeof b, "%s  %s", k ? "{O}" : "{X}", t); const float w = ti_text(b, x, yc, cap, 0, a); hit_add(k ? HIT_BACK : HIT_OK, x - 20.0f, y, w + 40.0f, TI_BAND); x += w + 44.0f; }
    const float vw = ti_width("1.09", 11.0f); ti_text("1.09", RES_W - 30.0f - vw, yc, 11.0f, 3, a);
    hud_k = g_ti_hk;
    glPopMatrix(); glMatrixMode(GL_PROJECTION); glPopMatrix(); glMatrixMode(GL_MODELVIEW);
    glColor4f(1, 1, 1, 1); glDisable(GL_BLEND); glEnable(GL_DEPTH_TEST); glEnable(GL_FOG); glEnable(GL_ALPHA_TEST);
}
enum { HIT_LESS = 50 };      // + row: the left half of a value with arrows
typedef struct { const char *label; char value[48]; int act; } TiRow;      // value: at the right end of the row
static void ti_rows(const TiRow *it, int n, int sel, float y0, float w, int panel, float a) {
    const float cap = ti_cap(), vc = cap * 0.72f, step = 54.0f; char t[96], v[96];
    if (panel) ti_rect(TI_X - 16.0f, y0 - 30.0f, w + 16.0f, n * step + 6.0f, 0.02f, 0.02f, 0.04f, 0.42f * a);
    for (int i = 0; i < n; i++) { const float yc = y0 + i * step; const int on = i == sel;
        if (on) ti_mark(TI_X - 16.0f, yc - 24.0f, w + 16.0f, 48.0f, a);
        float vw = 0.0f; if (it[i].value[0]) { mn_tc(it[i].value, v, sizeof v); vw = ti_width(v, vc); ti_text(v, TI_X + w - 16.0f - vw, yc, vc, on ? 2 : 3, a); if (strchr(v, '<')) hit_add(HIT_LESS + i, TI_X + w - 40.0f - vw, yc - step * 0.5f, vw * 0.5f + 24.0f, step); vw += 24.0f; }
        hit_add(i, TI_X - 16.0f, yc - step * 0.5f, w + 16.0f, step);
        mn_tc(it[i].label, t, sizeof t); ti_text(t, TI_X, yc, fb_fit(t, cap, w - 16.0f - vw), on, a); }
}
static void ti_note(const char *note, float a) { if (note[0]) ti_text(note, TI_X, RES_H - TI_BAND - 22.0f, fb_fit(note, fminf(ts(12.0f), 16.0f), RES_W - 2.0f * TI_X), 4, a); }
static unsigned ti_pad(SceCtrlData *pad, unsigned *prev, float dt) {      // the buttons pressed this frame; the left stick counts as the d-pad, and a direction held down repeats
    static float rep; static unsigned held; const unsigned dirs = SCE_CTRL_UP | SCE_CTRL_DOWN | SCE_CTRL_LEFT | SCE_CTRL_RIGHT;
    sceCtrlPeekBufferPositive(0, pad, 1); unsigned b = pad->buttons;
    if (pad->ly < 60) b |= SCE_CTRL_UP; if (pad->ly > 196) b |= SCE_CTRL_DOWN; if (pad->lx < 60) b |= SCE_CTRL_LEFT; if (pad->lx > 196) b |= SCE_CTRL_RIGHT;
    unsigned p = b & ~*prev; if ((b & dirs) != held) { held = b & dirs; rep = 0.4f; } else if (held && *prev != 0xffffffffu && (rep -= dt) <= 0.0f) { rep = 0.14f; p |= held; }
    *prev = b; touch_poll(); return p;
}
static float ti_dt(uint64_t *last) { const uint64_t n = sceKernelGetProcessTimeWide(); float d = (float)(n - *last) * 1e-6f; *last = n; return d > 0.1f ? 0.1f : d; }
static int slot_info(int slot, int *lvl, int *cyc) {      // is there a hunter in this slot; its level and cycle (read straight from the save file)
    FILE *f = save_open(slot); if (!f) return 0;
    uint32_t hd[3] = { 0, 0, 0 }; int ok = fread(hd, sizeof hd, 1, f) == 1 && hd[0] == 0x31534242u; *lvl = 1; *cyc = 1;
    if (ok && fseek(f, (long)(sizeof hd + sizeof(MapState) * (size_t)MAX_MAPS), SEEK_SET) == 0) {
        EchoSave es; memset(&es, 0, sizeof es); size_t nr = fread(&es, 1, sizeof es, f);
        if (nr >= offsetof(EchoSave, doll_met) + sizeof(int)) { int t = 0, good = 1; for (int i = 0; i < 5; i++) { if (es.stats[i] < 1 || es.stats[i] > 99) good = 0; t += es.stats[i]; } int arc = 10; if (nr >= offsetof(EchoSave, arcane) + sizeof(int) && es.arcane >= 1 && es.arcane <= 99) arc = es.arcane; if (good) *lvl = t + arc - 50; }
        if (nr >= offsetof(EchoSave, ng) + sizeof(int) && es.ng >= 0 && es.ng < 100) *cyc = es.ng + 1;
        g_si_boss[slot] = (es.gas_dead != 0) + ((nr >= offsetof(EchoSave, gb_dead) + sizeof(int)) ? es.gb_dead != 0 : 0) + ((nr >= offsetof(EchoSave, gh_dead) + sizeof(int)) ? es.gh_dead != 0 : 0) + ((nr >= offsetof(EchoSave, cb_dead) + sizeof(int)) ? es.cb_dead != 0 : 0);
        { char sp_[96]; slot_file(sp_, sizeof sp_, "story", "txt", slot); FILE *sf_ = fopen(sp_, "r"); if (sf_) { int v_ = 0; if (fscanf(sf_, "%d", &v_) == 1 && (v_ & 4)) g_si_boss[slot]++; fclose(sf_); } }      /* rom_boss: her death is in the story file */
    }
    fclose(f); return 1;
}
// ------------------------------------------------------------------ credits: credits.txt (made from the game's own credit widgets), scrolled over the title art
static void controls_run(void) {      // the button layout, reached from the settings
    static const char *K[15] = { "Left stick", "Right stick", "{R1}", "{L1}", "{SQUARE}", "{TRIANGLE}", "{O}", "{X}", "{D-PAD UP}", "{D-PAD DOWN}", "{D-PAD LEFT}", "{D-PAD RIGHT}", "Front screen", "{R1}", "{START}" };
    static const char *A[15] = { "Move  (a light push walks)", "Look around", "Attack  (hold for a charged attack)", "Fire the pistol  (hold to aim, with {SQUARE})", "Transform your weapon", "Drink a blood vial", "Tap to roll,  hold to sprint", "Open, talk, use, pick up", "Use the quick item  (tap twice to cycle)", "Lock on or off", "Swap the left hand weapon", "Swap the right hand weapon", "Tap to lock on,  flick to change target", "Visceral attack on a staggered enemy", "Open the menu" };
    SceCtrlData pad; unsigned prev = 0xffffffffu; uint64_t last = sceKernelGetProcessTimeWide(); touch_reset();
    for (;;) {
        const unsigned p = ti_pad(&pad, &prev, ti_dt(&last)); if (p & (SCE_CTRL_CIRCLE | SCE_CTRL_CROSS | SCE_CTRL_START)) break;
        ti_begin(0, 1.0f); ti_rect(0, 0, (float)RES_W, (float)RES_H, 0.02f, 0.02f, 0.04f, 0.80f); ti_title("CONTROLS", 1.0f);
        const float cap = fminf(ts(11.0f), 15.0f);
        for (int i = 0; i < 15; i++) { const int col = i / 8, row = i % 8; const float x = col ? 500.0f : TI_X, yc = 118.0f + row * 48.0f, kw = 124.0f;
            ti_text(K[i], x, yc, fb_fit(K[i], cap, kw - 10.0f), 2, 1.0f); ti_text(A[i], x + kw, yc, fb_fit(A[i], cap, (col ? RES_W - 30.0f : 480.0f) - x - kw), 0, 1.0f); }
        ti_end(NULL, "BACK", 1.0f); if (g_tch.tap && hit_at(g_tch.x, g_tch.y) == HIT_BACK) break;
        vglSwapBuffers(GL_FALSE);
    }
}
static void credits_run(void) {
    char *buf = NULL; long bn = 0; FILE *f = fopen("ux0:data/bbpsx/credits.txt", "rb"); if (!f) f = fopen("app0:credits.txt", "rb");
    if (f) { fseek(f, 0, SEEK_END); bn = ftell(f); fseek(f, 0, SEEK_SET); if (bn > 0 && bn < 400000) { buf = malloc((size_t)bn + 2); if (buf && fread(buf, 1, (size_t)bn, f) != (size_t)bn) { free(buf); buf = NULL; } } fclose(f); }
    int nl = 0, cap = 0; char **ln = NULL; float *ly = NULL;
    if (buf) {
        buf[bn] = 0; char *q = buf;
        while (*q) { char *e = strchr(q, '\n'); if (e) *e = 0; size_t L = strlen(q); if (L && q[L - 1] == '\r') q[L - 1] = 0;
            if (nl >= cap) { cap = cap ? cap * 2 : 512; ln = realloc(ln, sizeof(char *) * (size_t)cap); ly = realloc(ly, sizeof(float) * (size_t)cap); }
            ln[nl++] = q; if (!e) break; q = e + 1; }
    }
    static const char *none[1] = { "NO CREDITS FILE FOUND  (ux0:data/bbpsx/credits.txt)" };
    float tot = 0.0f;
    for (int i = 0; i < nl; i++) { ly[i] = tot; char c = ln[i][0]; tot += !c ? 22.0f : (c == 'H' ? 56.0f : (c == 'T' ? 30.0f : 24.0f)); }
    SceCtrlData pad; sceCtrlPeekBufferPositive(0, &pad, 1); unsigned prev = 0xffffffffu; float pos = -(float)RES_H * 0.85f, spd = 38.0f; int paused = 0; touch_reset();
    uint64_t tl = sceKernelGetProcessTimeWide();
    for (;;) {
        sceCtrlPeekBufferPositive(0, &pad, 1); unsigned p = pad.buttons & ~prev; prev = pad.buttons;
        uint64_t tn = sceKernelGetProcessTimeWide(); float dt = (float)(tn - tl) * 1e-6f; if (dt > 0.1f) dt = 0.1f; tl = tn;
        if (p & (SCE_CTRL_CIRCLE | SCE_CTRL_START)) break;
        if (p & SCE_CTRL_CROSS) paused = !paused;
        float mv = 0.0f; if (pad.buttons & SCE_CTRL_DOWN) mv = 260.0f; if (pad.buttons & SCE_CTRL_UP) mv = -260.0f;
        if (pad.ly > 196) mv = 260.0f * (pad.ly - 196) / 59.0f; if (pad.ly < 60) mv = -260.0f * (60 - pad.ly) / 60.0f;
        if (pad.buttons & SCE_CTRL_RTRIGGER) mv += 400.0f; if (pad.buttons & SCE_CTRL_LTRIGGER) mv -= 400.0f;
        touch_poll(); if (g_tch.tap) { const int h = hit_at(g_tch.x, g_tch.y); if (h == HIT_BACK) break; paused = !paused; } if (g_tch.down) { mv = 0.0f; pos -= g_tch.dy; }      // a finger drags the text, a tap stops it
        pos += (paused || g_tch.down ? 0.0f : spd) * dt + mv * dt; if (pos < -(float)RES_H * 0.85f) pos = -(float)RES_H * 0.85f;
        if (nl && pos > tot + (float)RES_H * 0.15f) break;
        ti_begin(0, 1.0f); ti_rect(0, 0, (float)RES_W, (float)RES_H, 0.02f, 0.02f, 0.04f, 0.6f);
        float top = RES_H * 0.10f, bot = RES_H - TI_BAND - 24.0f;
        if (!nl) hud_text(none[0], RES_W * 0.5f, RES_H * 0.5f, 2.5f, 0.9f, 0.55f, 0.45f, 1.0f);
        for (int i = 0; i < nl; i++) {
            float y = (float)RES_H + ly[i] - (pos + (float)RES_H * 0.85f);
            if (y < top - 60.0f || y > bot + 10.0f) continue;
            char c = ln[i][0]; if (!c) continue;
            const char *t = ln[i] + 2; float sz = c == 'H' ? 4.0f : (c == 'T' ? 2.6f : 2.3f);
            float w = fb_run(t, 0, 0, 5.0f * sz, 0, 0, 0, 0, 0); float maxw = RES_W - 60.0f; if (w > maxw) sz *= maxw / w;
            float a = 1.0f; if (y < top + 40.0f) a = (y - top + 20.0f) / 60.0f; if (y > bot - 50.0f) a = (bot - y) / 50.0f; if (a <= 0.0f) continue; if (a > 1.0f) a = 1.0f;
            if (c == 'H') hud_text_mc(t, RES_W * 0.5f, y, sz, 0.95f, 0.82f, 0.50f, a);
            else if (c == 'T') hud_text_mc(t, RES_W * 0.5f, y, sz, 0.72f, 0.66f, 0.56f, a);
            else hud_text_mc(t, RES_W * 0.5f, y, sz, 0.96f, 0.95f, 0.92f, a);
        }
        { const char *l_ = "Bloodborne PSX is a fan project. Bloodborne is a trademark of Sony Interactive Entertainment.  Rebuilt by Fuxkhead"; ti_text(l_, RES_W * 0.5f - ti_width(l_, 9.0f) * 0.5f, RES_H - TI_BAND - 12.0f, 9.0f, 3, 1.0f); }
        ti_end(paused ? "RESUME" : "PAUSE", "BACK", 1.0f);
        vglSwapBuffers(GL_FALSE);
    }
    free(ln); free(ly); free(buf);
    do { sceCtrlPeekBufferPositive(0, &pad, 1); } while (pad.buttons & (SCE_CTRL_CROSS | SCE_CTRL_CIRCLE | SCE_CTRL_START));
}
static const char *origin_name(int i);      // ui/creator.c
static void slot_save(int k) { g_slot = k; FILE *f = fopen("ux0:data/bbpsx/slot.txt", "w"); if (f) { fprintf(f, "%d\n", k); fclose(f); } }
static void hunter_erase(int k) { static const char *N[4] = { "lastpos", "ladders", "story", "storyb" }; char p[96]; save_delete(k); look_delete(k); for (int i = 0; i < 4; i++) { slot_file(p, sizeof p, N[i], "txt", k); remove(p); } }
enum { L_MAIN, L_HUNTER, L_PICK, L_REPLACE, L_SETTINGS };      // the main page; what to do with one hunter; the three hunters; the same, to give one up for a new game; settings
enum { A_CONTINUE = 1, A_LOAD, A_NEW, A_SETTINGS, A_CREDITS, A_PLAY, A_PLUS, A_LOOK, A_ERASE, A_TEXT, A_LANG, A_VOL0, A_VOL1, A_VOL2, A_CONTROLS };
typedef struct { int have[3], lvl[3], cyc[3]; Look look[3]; } Hunters;
static void hunter_label(const Hunters *h, int k, char *o, size_t n) { if (h->look[k].name[0]) snprintf(o, n, "\1%s", h->look[k].name); else snprintf(o, n, "HUNTER %d", k + 1); }
static void ti_cards(const Hunters *h, int sel, float a) {
    const float cap = ti_cap(); char t[96], l[64], v[128];
    for (int k = 0; k < 3; k++) { const float y = 104.0f + k * 122.0f; const int on = k == sel;
        ti_rect(TI_X, y, 500.0f, 106.0f, 0.03f, 0.03f, 0.05f, 0.62f * a); if (on) ti_mark(TI_X, y, 500.0f, 106.0f, a); hit_add(k, TI_X, y, 500.0f, 114.0f);
        if (!h->have[k]) { mn_tc("BEGIN A NEW HUNTER", t, sizeof t); ti_text(t, TI_X + 26.0f, y + 53.0f, cap * 0.85f, on ? 1 : 3, a); continue; }
        hunter_label(h, k, l, sizeof l); mn_tc(l, t, sizeof t); ti_text(t, TI_X + 26.0f, y + 36.0f, cap * 1.1f, on, a);
        snprintf(l, sizeof l, "LEVEL %d", h->lvl[k]); mn_tc(l, t, sizeof t); snprintf(v, sizeof v, "%s%s", t, h->cyc[k] > 1 ? "   NG+" : "");
        if (h->look[k].name[0]) { mn_tc(origin_name(h->look[k].origin), t, sizeof t); snprintf(v + strlen(v), sizeof v - strlen(v), "   %s", t); }
        ti_text(v, TI_X + 26.0f, y + 74.0f, fb_fit(v, cap * 0.72f, 450.0f), on ? 2 : 3, a); }
}
static int title_run(void) {      // returns 1 for new game plus (g_slot is the chosen hunter)
    { FILE *sf_ = fopen("ux0:data/bbpsx/slot.txt", "r"); if (sf_) { int v_; if (fscanf(sf_, "%d", &v_) == 1 && v_ >= 0 && v_ < 3) g_slot = v_; fclose(sf_); } }
    { FILE *f = fopen("ux0:data/bbpsx/volume.txt", "r"); if (f) { int a, b, c; if (fscanf(f, "%d %d %d", &a, &b, &c) == 3) { vol_set(0, a); vol_set(1, b); vol_set(2, c); } fclose(f); } }      // (the sound itself starts later)
    uint64_t th0 = sceKernelGetProcessTimeWide(); while ((sceKernelGetProcessTimeWide() - th0) < 1800000ull) { splash_draw(0.0f, 1); vglSwapBuffers(GL_FALSE); }      // the boot logo stays up for a moment first
    g_spl_on = 0; title_load(); g_back_tex = title_pic("menuback.bin", &g_back_w, &g_back_h);
    Hunters h; memset(&h, 0, sizeof h); TiRow it[8]; char note[96] = "", head[64];
    SceCtrlData pad; unsigned prev = 0xffffffffu; uint64_t t0 = sceKernelGetProcessTimeWide(), last = t0;
    int level = L_MAIN, sel = 0, cs = 0, sure = 0, ask = 0, yes = 0, res = -1, rf = 0;      // ask: the system's window is open; sure: it could not be opened, X again will do
    touch_reset();
    while (res < 0) {
        if (rf-- <= 0) { for (int k = 0; k < 3; k++) { h.have[k] = slot_info(k, &h.lvl[k], &h.cyc[k]); memset(&h.look[k], 0, sizeof h.look[k]); look_read(k, &h.look[k]); } rf = 90; }      // the save files are only read again when something may have changed
        const int any = h.have[0] || h.have[1] || h.have[2]; int n = 0; memset(it, 0, sizeof it);
        #define ROW(l, a) (it[n].label = l, it[n].act = a, &it[n++])
        if (level == L_MAIN) {
            if (h.have[g_slot]) { TiRow *r = ROW("CONTINUE", A_CONTINUE); if (h.look[g_slot].name[0]) snprintf(r->value, sizeof r->value, "\1%s", h.look[g_slot].name); else snprintf(r->value, sizeof r->value, "HUNTER %d", g_slot + 1); }
            if (any) ROW("LOAD GAME", A_LOAD); ROW("NEW GAME", A_NEW); ROW("SETTINGS", A_SETTINGS); ROW("CREDITS", A_CREDITS);
        } else if (level == L_HUNTER) {
            ROW("CONTINUE", A_PLAY); { TiRow *r = ROW("NEW GAME PLUS", A_PLUS); if (g_si_boss[cs] < 5) snprintf(r->value, sizeof r->value, "%d OF 5 BOSSES", g_si_boss[cs]); } ROW("CHANGE APPEARANCE", A_LOOK); ROW("DELETE THIS HUNTER", A_ERASE);
        } else if (level == L_SETTINGS) {
            snprintf(ROW("TEXT SIZE", A_TEXT)->value, 48, "<  %s  >", TXT_NAMES[g_txt_i]); snprintf(ROW("LANGUAGE", A_LANG)->value, 48, "\1<  %s  >", g_lang ? "Italiano" : "English");
            snprintf(ROW("MUSIC AND AMBIENCE", A_VOL1)->value, 48, "\1<  %d%%  >", g_vlm_pc[1]); snprintf(ROW("SOUND EFFECTS", A_VOL0)->value, 48, "\1<  %d%%  >", g_vlm_pc[0]); snprintf(ROW("VOICES", A_VOL2)->value, 48, "\1<  %d%%  >", g_vlm_pc[2]);
            ROW("CONTROLS", A_CONTROLS);
        } else n = 3;      // the cards
        if (sel >= n) sel = n - 1;

        const float dt = ti_dt(&last); unsigned p = ti_pad(&pad, &prev, dt); float fade = (float)(last - t0) * 1e-6f / 0.8f; if (fade > 1.0f) fade = 1.0f;
        int ok = 0, back = 0, step = 0;
        if (ask) { p = 0; const int a = ask_done(); if (a >= 0) { ask = 0; yes = a; prev = 0xffffffffu; touch_reset(); } }      // the window has the buttons and the fingers
        else {
            const int was = sel; if ((p & SCE_CTRL_UP) && sel > 0) sel--; if ((p & SCE_CTRL_DOWN) && sel < n - 1) sel++;
            step = ((p & SCE_CTRL_RIGHT) != 0) - ((p & SCE_CTRL_LEFT) != 0); ok = (p & (SCE_CTRL_CROSS | SCE_CTRL_START)) != 0; back = (p & SCE_CTRL_CIRCLE) != 0;
            int over = g_tch.down && !g_tch.moved ? hit_at(g_tch.x, g_tch.y) : -1; if (over >= HIT_LESS && over < HIT_LESS + n) over -= HIT_LESS; if (over >= 0 && over < n) sel = over;      // the row under the finger lights up; lifting the finger picks it
            if (g_tch.tap) { const int hit = hit_at(g_tch.x, g_tch.y); if (hit == HIT_BACK) back = 1; else if (hit == HIT_OK) ok = 1; else if (hit >= HIT_LESS && hit < HIT_LESS + n) { sel = hit - HIT_LESS; step = -1; } else if (hit >= 0 && hit < n) { sel = hit; ok = 1; } }
            if (sel != was) { sure = 0; note[0] = 0; }
        }
        const int act = level == L_PICK || level == L_REPLACE ? 0 : it[sel].act; const char *q = NULL; const int page = level;
        if (back && level != L_MAIN) { sel = level == L_HUNTER ? cs : 0; level = level == L_HUNTER ? L_PICK : L_MAIN; sure = 0; note[0] = 0; }
        else if (level == L_SETTINGS && (step || (ok && it[sel].value[0]))) {
            const int d = step ? step : 1;
            if (act == A_TEXT) { g_txt_i = (g_txt_i + d + 3) % 3; txt_save(); } else if (act == A_LANG) { g_lang = !g_lang; lang_save(); }
            else if (act >= A_VOL0 && act <= A_VOL2) { const int k = act - A_VOL0; vol_set(k, g_vlm_pc[k] + 10 * d); vol_save(); }
        } else if (ok) {
            rf = 0;
            if (level == L_PICK) { if (h.have[sel]) { cs = sel; level = L_HUNTER; sel = 0; } else { slot_save(sel); res = 0; } }
            else if (level == L_REPLACE) q = "Erase this hunter and start a new game?";
            else if (act == A_CONTINUE) res = 0;
            else if (act == A_LOAD) { level = L_PICK; sel = h.have[g_slot] ? g_slot : 0; }
            else if (act == A_NEW) { int k = 0; while (k < 3 && h.have[k]) k++; if (k < 3) { slot_save(k); res = 0; } else { level = L_REPLACE; sel = 0; snprintf(note, sizeof note, "ALL HUNTERS TAKEN  CHOOSE ONE TO ERASE"); } }
            else if (act == A_SETTINGS) { level = L_SETTINGS; sel = 0; }
            else if (act == A_CREDITS || act == A_CONTROLS) { if (act == A_CREDITS) credits_run(); else controls_run(); prev = 0xffffffffu; last = sceKernelGetProcessTimeWide(); touch_reset(); continue; }
            else if (act == A_PLAY || act == A_LOOK) { slot_save(cs); g_look_edit = act == A_LOOK; res = 0; }
            else if (act == A_PLUS) { if (g_si_boss[cs] < 5) snprintf(note, sizeof note, "DEFEAT ALL FIVE BOSSES FIRST"); else q = "Begin New Game Plus with this hunter?"; }
            else if (act == A_ERASE) q = "Erase this hunter? The saved game will be lost.";
        }
        if (q && sure) { yes = 1; sure = 0; note[0] = 0; }
        else if (q && ask_open(tr(q))) ask = 1;
        else if (q) { sure = 1; snprintf(note, sizeof note, act == A_PLUS ? "PRESS X AGAIN TO BEGIN NEW GAME PLUS" : "THIS ERASES THE HUNTER  PRESS X AGAIN"); }
        if (yes) { yes = 0; rf = 0;
            if (level == L_REPLACE) { hunter_erase(sel); slot_save(sel); res = 0; }
            else if (act == A_PLUS) { slot_save(cs); res = 1; }
            else if (act == A_ERASE) { hunter_erase(cs); level = L_PICK; sel = cs; snprintf(note, sizeof note, "HUNTER %d ERASED", cs + 1); } }
        if (res >= 0) break;
        if (level != page) continue;      // another page now: its rows first

        ti_begin(level == L_MAIN, fade);
        if (level == L_MAIN) ti_rows(it, n, sel, 206.0f, 430.0f, 0, fade);
        else if (level == L_HUNTER) { hunter_label(&h, cs, head, sizeof head); ti_title(head, 1.0f); ti_rows(it, n, sel, 136.0f, 520.0f, 1, 1.0f); }
        else if (level == L_SETTINGS) { ti_title("SETTINGS", 1.0f); ti_rows(it, n, sel, 136.0f, 560.0f, 1, 1.0f); }
        else { ti_title(level == L_PICK ? "CHOOSE YOUR HUNTER" : "WHICH HUNTER WILL YOU GIVE UP?", 1.0f); ti_cards(&h, sel, 1.0f); }
        ti_note(note, fade); ti_end(level == L_SETTINGS && it[sel].value[0] ? "CHANGE" : "SELECT", level == L_MAIN ? NULL : "BACK", fade);
        vglSwapBuffers(ask ? GL_TRUE : GL_FALSE);      // GL_TRUE: the system draws its window on top
        #undef ROW
    }
    for (int k = 0; k < 2; k++) { char t[48]; ti_begin(0, 1.0f); mn_tc("LOADING", t, sizeof t); ti_text(t, TI_X, RES_H - TI_BAND - 34.0f, 24.0f, 2, 1.0f); ti_end(NULL, NULL, 1.0f); vglSwapBuffers(GL_FALSE); }
    do { sceCtrlPeekBufferPositive(0, &pad, 1); } while (pad.buttons & (SCE_CTRL_CROSS | SCE_CTRL_START));
    title_free();      // before the maps load
    return res;
}
static void splash_overlay(void) {      // drawn over every game frame until the world has been running for a while: it stays up through the loading and the first seconds of play
    if (!g_spl_on) return;
    float el = (float)(sceKernelGetProcessTimeWide() - g_spl_t0) * 1e-6f; g_spl_fr++;
    if (g_spl_fade0 < 0.0f && ((g_spl_fr >= 150 && el >= 4.0f) || el >= 9.0f)) { g_spl_fade0 = el; FILE *lg_ = log_on() ? fopen("ux0:data/bbpsx/splash_log.txt", "a") : NULL; if (lg_) { fprintf(lg_, "fade starts after %.1f s, %d frames\n", el, g_spl_fr); fclose(lg_); } }      // (or 9 s whatever the frame rate)      // 150 frames and 4 s: shaders compiled, the first map drawn
    float f = g_spl_fade0 < 0.0f ? 0.0f : (el - g_spl_fade0) / 0.8f;
    if (f >= 1.0f) { if (g_spl_tex) glDeleteTextures(1, &g_spl_tex); g_spl_tex = 0; g_spl_on = 0; return; }
    splash_draw(f, 0);
}
