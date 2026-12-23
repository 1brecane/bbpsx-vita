// ui/style.c: the look every menu shares, in screen pixels (hud_k = 1): title at the top left, rows on the left, the buttons in a dark band along the bottom
static void mn_tc(const char *src, char *dst, int cap);      // (menu.c: translated, in Capitalised Words)
#define TI_X 40.0f
#define TI_BAND 48.0f
static void ti_rect(float x, float y, float w, float h, float r, float g, float b, float a) { glDisable(GL_TEXTURE_2D); hud_rect(x, y, w, h, r, g, b, a); glEnable(GL_TEXTURE_2D); }
static float ti_cap(void) { static const float K[3] = { 16.0f, 18.5f, 21.0f }; return K[g_txt_i]; }
static float ti_text(const char *t, float x, float yc, float cap, int tone, float a) {      // vertically centred on yc; tone 0 grey, 1 picked, 2 gold, 3 dim, 4 warning
    static const float C[5][3] = { { 0.77f, 0.75f, 0.70f }, { 1.0f, 0.97f, 0.86f }, { 0.95f, 0.88f, 0.70f }, { 0.60f, 0.58f, 0.54f }, { 0.95f, 0.60f, 0.50f } };
    fb_run(t, x + 1.0f, yc - cap * 0.5f + 1.5f, cap, 0, 0, 0, 0.75f * a, 1); return fb_run(t, x, yc - cap * 0.5f, cap, C[tone][0], C[tone][1], C[tone][2], a, 1);
}
static float ti_width(const char *t, float cap) { return fb_run(t, 0, 0, cap, 0, 0, 0, 0, 0); }
static void ti_title(const char *t, float a) { char b[96]; mn_tc(t, b, sizeof b); ti_text(b, TI_X, 48.0f, fb_fit(b, 24.0f, 560.0f), 2, a); ti_rect(TI_X, 80.0f, 320.0f, 1.0f, 0.78f, 0.69f, 0.48f, 0.7f * a); }
static void ti_mark(float x, float y, float w, float h, float a) { ti_rect(x, y, w, h, 0.85f, 0.75f, 0.55f, 0.18f * a); ti_rect(x, y, 4.0f, h, 0.93f, 0.81f, 0.55f, a); }
enum { HIT_OK = 100, HIT_BACK };
static float ti_band(const char *ok, const char *back, float a) {      // the band: what X does (touching a row does the same) and the way back
    const float y = RES_H - TI_BAND, yc = RES_H - TI_BAND * 0.5f, cap = fminf(ts(12.0f), 17.0f); float x = TI_X; char t[64], b[80];
    ti_rect(0, y, (float)RES_W, TI_BAND, 0.015f, 0.015f, 0.03f, 0.84f * a); ti_rect(0, y, (float)RES_W, 1.0f, 0.78f, 0.69f, 0.48f, 0.45f * a);
    for (int k = 0; k < 2; k++) { const char *s = k ? back : ok; if (!s) continue;
        mn_tc(s, t, sizeof t); snprintf(b, sizeof b, "%s  %s", k ? "{O}" : "{X}", t); const float w = ti_text(b, x, yc, cap, 0, a); hit_add(k ? HIT_BACK : HIT_OK, x - 20.0f, y, w + 40.0f, TI_BAND); x += w + 44.0f; }
    const float vw = ti_width("1.09", 11.0f); ti_text("1.09", RES_W - 30.0f - vw, yc, 11.0f, 3, a); return x;      // where the next hint could go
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
