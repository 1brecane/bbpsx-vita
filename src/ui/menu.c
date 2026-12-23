// ui/menu.c: START menu, storage, workshop
static void mn_slot(float sx, float sy, float S, int sel) {
    { const UiTex *ms_ = ic_get("M_Slot");      // menu_art: the ornate slot frame (menuart.bin); the picked slot is bright with a gold edge, the others are dimmed
      if (ms_) { ic_quad(ms_, sx, sy, S, S); glDisable(GL_TEXTURE_2D);
        float X = sx * hud_k, Y = sy * hud_k, Z = S * hud_k;
        if (!sel) hud_rect(X, Y, Z, Z, 0.0f, 0.0f, 0.0f, 0.38f);
        else { float b = 2.5f * hud_k; hud_rect(X - b, Y - b, Z + 2 * b, b, 0.95f, 0.82f, 0.45f, 1); hud_rect(X - b, Y + Z, Z + 2 * b, b, 0.95f, 0.82f, 0.45f, 1); hud_rect(X - b, Y, b, Z, 0.95f, 0.82f, 0.45f, 1); hud_rect(X + Z, Y, b, Z, 0.95f, 0.82f, 0.45f, 1); }
        return; } }
    glEnable(GL_TEXTURE_2D); ui_quad("T_FrameHighlightYellow", sx, sy, S, S, 1.0f, sel ? 1.0f : 0.55f, sel ? 0.92f : 0.48f, sel ? 0.7f : 0.38f, 1.0f);
    if (sel) { glDisable(GL_TEXTURE_2D); float b = 3.0f * hud_k, X = sx * hud_k, Y = sy * hud_k, Z = S * hud_k;
        hud_rect(X - b, Y - b, Z + 2 * b, b, 0.95f, 0.8f, 0.4f, 1); hud_rect(X - b, Y + Z, Z + 2 * b, b, 0.95f, 0.8f, 0.4f, 1);
        hud_rect(X - b, Y, b, Z, 0.95f, 0.8f, 0.4f, 1); hud_rect(X + Z, Y, b, Z, 0.95f, 0.8f, 0.4f, 1); }
}
static void mn_tc(const char *src, char *dst, int cap) {      // menu_style: ALL CAPS menu text -> the title menu's Capitalised words; lone X / O / L1 / R1 become button icons
    if (*src == '\1') { snprintf(dst, (size_t)cap, "%s", src + 1); return; }      // already written the way it should look (a hunter's name)
    { const char *t = tr(src); if (t != src) { snprintf(dst, (size_t)cap, "%s", t); return; } }      // a translation is already written the way it should look
    int o = 0, inb = 0; const char *p = src;
    while (*p && o < cap - 8) {
        if (*p == '{') inb = 1; if (inb) { dst[o++] = *p; if (*p == '}') inb = 0; p++; continue; }
        if (isalnum((unsigned char)*p)) { const char *q = p; while (isalnum((unsigned char)*q) || *q == '\'') q++; int len = (int)(q - p);
            int btn = (len == 1 && (*p == 'X' || *p == 'O')) || (len == 2 && (!strncmp(p, "L1", 2) || !strncmp(p, "R1", 2)));
            if (btn) { dst[o++] = '{'; for (int k = 0; k < len; k++) dst[o++] = p[k]; dst[o++] = '}'; }
            else for (int k = 0; k < len && o < cap - 2; k++) { char c = p[k]; int first = k == 0 || (k > 0 && p[k - 1] == '/'); dst[o++] = first ? c : (c >= 'A' && c <= 'Z' ? c + 32 : c); }
            p = q; continue; }
        dst[o++] = *p++;
    }
    dst[o] = 0;
}
static void mn_bar(float x, float y, float w, float h) {      // menu_style: the faint light bar with two hair lines, as under the picked entry in the title menu
    glDisable(GL_TEXTURE_2D);
    hud_rect(x, y, w, h, 0.85f, 0.78f, 0.6f, 0.13f);
    hud_rect(x, y, w, 1.0f * hud_k, 0.9f, 0.84f, 0.66f, 0.35f); hud_rect(x, y + h - 1.0f * hud_k, w, 1.0f * hud_k, 0.9f, 0.84f, 0.66f, 0.35f);
}
static void mn_frame(float px, float py, float gw, float W, float Hh, const char *title) {      // menu_style: the world dimmed, the title centred in the title menu's serif with a short gold rule (same look as the tombstone and title menus)
    glEnableClientState(GL_TEXTURE_COORD_ARRAY); glDisable(GL_TEXTURE_2D);
    hud_rect(0, 0, RES_W, RES_H, 0, 0, 0, 0.72f);
    char tb_[96]; mn_tc(title, tb_, sizeof tb_); float tw_ = fb_run(tb_, 0, 0, 24.0f, 0, 0, 0, 0, 0);
    fb_run(tb_, W * 0.5f - tw_ * 0.5f, py - 8.0f, 24.0f, 0.95f, 0.88f, 0.7f, 1.0f, 1);
    glDisable(GL_TEXTURE_2D);
    hud_rect((W * 0.5f - 150.0f) * hud_k, (py + 30.0f) * hud_k, 300.0f * hud_k, 1.0f * hud_k, 0.75f, 0.66f, 0.45f, 0.7f);
    (void)gw;
}
static void mn_sc(const char *src, char *dst, int cap) {      // menu_style: ALL CAPS description -> normal sentence case (capital after a full stop, names kept)
    static const char *NM[] = { "Hunter's Dream", "Hunter's Workshop", "Hunter's Mark", "Gehrman", "Yharnam", "Eileen", "Djura", "Gascoigne", "Micolash", "Henryk", "Ludwig", "Bloodborne", "Doll", "Messenger", "Cleric", "Blood Echoes", "Insight", "Cainhurst", "Byrgenwerth", "Hemwick", "Blades of Mercy", "Saw Cleaver", "Threaded Cane", "Hunter Axe", "Ludwig's", "Kirkhammer", "Bone Ash", "Moonlight Sword" };
    int o = 0, cn = 1, inb = 0;
    for (const char *p = src; *p && o < cap - 2; p++) {
        char c = *p; if (c == '{') inb = 1;
        if (inb) { dst[o++] = c; if (c == '}') inb = 0; continue; }
        if (c >= 'A' && c <= 'Z') { int lone = !((p > src && isalpha((unsigned char)p[-1])) || isalpha((unsigned char)p[1])); dst[o++] = (cn || (lone && c == 'I')) ? c : c + 32; cn = 0; }
        else if (c >= 'a' && c <= 'z') { dst[o++] = cn ? c - 32 : c; cn = 0; }
        else { dst[o++] = c; if (c == '\n') cn = 1; else if ((c == '.' || c == '!' || c == '?') && (p[1] == ' ' || p[1] == '\n' || !p[1])) cn = 1; else if (c != ' ' && c != '"' && c != '(') cn = 0; }
    }
    dst[o] = 0;
    for (unsigned k = 0; k < sizeof NM / sizeof NM[0]; k++) { size_t L = strlen(NM[k]); for (char *q = dst; *q; q++) if (!strncasecmp(q, NM[k], L) && !isalpha((unsigned char)q[L]) && (q == dst || !isalpha((unsigned char)q[-1]))) memcpy(q, NM[k], L); }
}
static void mn_lines(const char *d, float x, float y, float cap, float step, float maxw, float maxh) {      // description text in the menu serif, sentence case; honours \n, word-wraps to maxw and shrinks until it fits maxh (hud units)
    static char sc[1200]; const char *t = tr(d); if (t != d) snprintf(sc, sizeof sc, "%s", t); else mn_sc(d, sc, sizeof sc);
    char ln[200]; float k = TXT_K[g_txt_i];
    for (;; k *= 0.92f) {      // how tall is it at this size?
        int n = 0; for (const char *q = sc; *q; n++) { q += fb_line(q, cap * 0.92f * k, maxw, ln, sizeof ln); if (*q == '\n') q++; else while (*q == ' ') q++; }
        if (n * step * k <= maxh || k < 0.7f) break;
    }
    for (const char *q = sc; *q; y += step * k) { q += fb_line(q, cap * 0.92f * k, maxw, ln, sizeof ln); fb_draw(ln, x, y, cap * 0.92f * k, 0.86f, 0.82f, 0.72f, 1.0f, 1); if (*q == '\n') q++; else while (*q == ' ') q++; }
}
static void mn_panel(float dx, float dy, float dw, float dh) { glDisable(GL_TEXTURE_2D); hud_rect(dx * hud_k, dy * hud_k, dw * hud_k, dh * hud_k, 0.0f, 0.0f, 0.0f, 0.45f); }
static void mn_hint(const char *t, float W, float y) { char b_[256]; mn_tc(t, b_, sizeof b_); float cap = fb_fit(b_, ts(17.0f), W - 60.0f), w = fb_draw(b_, 0, 0, cap, 0, 0, 0, 0, 0); fb_draw(b_, W * 0.5f - w * 0.5f, y - (cap - 12.0f) * 0.6f, cap, 0.85f, 0.85f, 0.88f, 0.95f, 1); }      // the buttons, along the bottom
static void mn_footer(float px, float Hh, const char *t) { mn_hint(t, RES_W / hud_k, Hh - 40.0f); glDisable(GL_TEXTURE_2D); (void)px; }

static float mn_fa(const char *str, float x, float y, float capH, float r, float g, float b, float a, int draw) {      // menu_style: the same call as fa_run, but the text is drawn in the menu serif in Capitalised words
    char t_[200]; mn_tc(str, t_, sizeof t_); return fb_run(t_, x, y, capH * 0.88f, r, g, b, a, draw);
}
static int store_rows(int *kd, int *ix) {      // storage: every weapon / hat / garb you own, carried or kept; then your items
    int n = 0;
    for (int w = 0; w < NWPN; w++) if (w != 3 && (g_wown[w] || g_wstore[w])) { kd[n] = 0; ix[n++] = w; }
    for (int k = 1; k < 10; k++) if (g_att_own[0][k] || g_astore[0][k]) { kd[n] = 1; ix[n++] = k; }
    for (int k = 0; k < 8; k++) if (k != 6 && (g_att_own[1][k] || g_astore[1][k])) { kd[n] = 2; ix[n++] = k; }
    for (int i = 0; i < MAX_INV && n < 120; i++) if (g_inv[i].n > 0 && g_inv[i].key[0]) { kd[n] = 3; ix[n++] = i; }      // item_store: what is in your bag (X stores it)
    for (int i = 0; i < MAX_INV && n < 120; i++) if (g_istore[i].n > 0) { kd[n] = 4; ix[n++] = i; }      // item_store: what is already stored (X takes it back)
    return n;
}
static void store_draw(void) {
    float W = RES_W / hud_k, Hh = RES_H / hud_k; float px = W * 0.10f, py = Hh * 0.13f, gw = W * 0.80f;
    mn_frame(px, py, gw, W, Hh, "ITEM STORAGE");
    int kd[128], ix[128]; int n = store_rows(kd, ix); if (g_store_sel >= n) g_store_sel = n > 0 ? n - 1 : 0;
    const int vis = 7; int top = g_store_sel - vis / 2; if (top > n - vis) top = n - vis; if (top < 0) top = 0;
    if (n == 0) mn_fa("NOTHING TO STORE", px + 8, py + 74.0f, 24.0f, 0.7f, 0.66f, 0.58f, 1.0f, 1);
    for (int r = 0; r < vis && top + r < n; r++) { int i = top + r; float y = py + 70.0f + r * 46.0f; int sel = i == g_store_sel;
        int st = kd[i] == 0 ? g_wstore[ix[i]] : (kd[i] >= 3 ? kd[i] == 4 : g_astore[kd[i] - 1][ix[i]]);
        char nmb_[48]; const char *nm = kd[i] == 0 ? WPN[ix[i]].name : (kd[i] == 1 ? ATT_HAT_N[ix[i]] : (kd[i] == 2 ? ATT_BODY_N[ix[i]] : NULL));
        if (kd[i] >= 3) { const InvSlot *q_ = kd[i] == 3 ? &g_inv[ix[i]] : &g_istore[ix[i]]; if (q_->n > 1) snprintf(nmb_, sizeof nmb_, "%s X%d", q_->label, q_->n); else snprintf(nmb_, sizeof nmb_, "%s", q_->label); nm = nmb_; }
        if (sel) { glDisable(GL_TEXTURE_2D); mn_bar((px - 14) * hud_k, (y - 10) * hud_k, (gw + 28) * hud_k, 42.0f * hud_k); }
        float cr = sel ? 1.0f : 0.68f, cg = sel ? 0.95f : 0.66f, cb = sel ? 0.8f : 0.58f;
        mn_fa(nm, px + 8, y, 22.0f, cr, cg, cb, 1.0f, 1);
        const char *tx = st ? "STORED" : "CARRIED"; float vw = mn_fa(tx, 0, 0, 20.0f, 0, 0, 0, 0, 0); mn_fa(tx, px + gw - vw, y + 2, 20.0f, st ? 0.62f : cr, st ? 0.78f : cg, st ? 0.9f : cb, 1.0f, 1); }
    mn_footer(px, Hh, "{D-PAD UP}{D-PAD DOWN}  MOVE      X  STORE OR TAKE      O  BACK");
}
static const char *MN_WPN_S[4] = { "RIGHT HAND 1", "RIGHT HAND 2", "LEFT HAND 1", "LEFT HAND 2" };
static const char *MN_ATT[4] = { "HUNTER HAT", "HUNTER GARB", "HUNTER GLOVES", "HUNTER TROUSERS" }, *MN_ATT_A[4] = { "HAT", "GARB", "ARM", "LEG" }, *MN_ATT_S[4] = { "HEAD", "CHEST", "", "" };
static const char *MN_TOP[3] = { "ITEMS", "STATUS", "SYSTEM" }, *MN_TOP_D[3] = { "Look through everything you carry.", "Your hunter at a glance.", "Change the graphics and controls, or exit to the main menu." };

static int g_hud_q = -1;
static const char *UP_MAT[4] = { "BLOOD STONE SHARD", "TWIN BLOOD STONE SHARDS", "BLOOD STONE CHUNK", "BLOOD ROCK" };
static int up_mat_idx(int tier) {      // wpn_upgrade: the bag slot holding that tier of blood stone (matched by name), -1 if none
    for (int i = 0; i < MAX_INV; i++) { if (g_inv[i].n <= 0) continue; const char *k = g_inv[i].key, *l = g_inv[i].label;
        int tw = ci_has(k, "twin") || ci_has(l, "twin");
        if (tier == 0 && (ci_has(k, "shard") || ci_has(l, "shard")) && !tw) return i;
        if (tier == 1 && tw) return i;
        if (tier == 2 && (ci_has(k, "chunk") || ci_has(l, "chunk"))) return i;
        if (tier == 3 && (ci_has(k, "rock") || ci_has(l, "rock"))) return i; }
    return -1; }
static void up_need(int lv, int *tier, int *cnt) { int n = lv + 1; *tier = (n - 1) / 3; if (*tier > 3) *tier = 3; *cnt = *tier >= 3 ? 1 : ((n - 1) % 3) + 1; if (*tier >= 3) { *tier = 2; *cnt = 4; } }      // no_rock: +10 takes 4 chunks instead of a blood rock      // the next level (lv -> lv + 1): +1..+3 shards x1..3, +4..+6 twin shards, +7..+9 chunks, +10 a rock
static const int UP_W[13] = { 0, 1, 2, 14, 15, 4, 10, 11, 5, 6, 7, 8, 9 };      /* (14: the Burial Blade, listed after the Blood Spear) */
static int up_owned(int *out) { int n = 0; for (int i = 0; i < 13; i++) if (g_wown[UP_W[i]]) out[n++] = UP_W[i]; return n; }      // up_owned: the workbench lists only the weapons you own
static const int SHOP_COST[10] = { 120, 50, 60, 90, 30, 70, 450, 550, 40, 500 };      // vial, bullet, antidote, sedative, pebbles (x5), molotov cocktail
#define BENCH_X 26.5f      /* workbench (weapon upgrades): in the Hunters Workshop map. Its y was given without a sign, so both +27 and -27 count */
#define BENCH_Y 27.0f
#define BENCH_Z 4.6f
static int bench_near(float x, float y, float z) { return fabsf(z - BENCH_Z) < 1.8f && (hypotf(x - BENCH_X, y - BENCH_Y) < 2.2f || hypotf(x - BENCH_X, y + BENCH_Y) < 2.2f); }
static GLuint g_title_tex; static int g_title_w, g_title_h; static void title_quad(GLuint tex, float x, float y, float w, float h, float a);      // (defined with the title screen)
static float g_shop_x = 1e6f, g_shop_y = 1e6f;      // shop_msg: where the shop messenger stands (the map's BP_Store)      // blood vial, quicksilver bullet
static int g_adj_w, g_adj_gift;      // the adjuster is on the held weapons (of the gift messenger g_adj_gift: 1 cleaver + cane, 2 pistol + blunderbuss) and not on the hats
static float g_ht[6] = { 0.0f, 2.27f, -6.87f, 1.54f, -38.4f, 17.5f }; static int g_hat_adj; static float *g_hat_o; static Char *g_hat_ch;      // messenger_hats: sideways / front-back / up (cm) and size of the hats; g_hat_o = the hats' own rest positions
static float g_wt[4][7] = { { 0.00f, 0.13f, 0.00f, 1.000f, 1.3f, 0.5f, 0.0f }, { 0.07f, 0.07f, 0.00f, 1.160f, 27.4f, -51.5f, 5.3f }, { -3.54f, 0.00f, 0.00f, 1.000f, -0.0f, -0.3f, 37.2f }, { 0.00f, 0.00f, -6.34f, 1.000f, 0.0f, 0.0f, 0.0f } }; static int g_wsel;      // built-in positions of the held weapons (cleaver, cane, pistol, blunderbuss) static int g_wsel;      // messenger_weapons: per weapon (cleaver, cane, pistol, blunderbuss): side, front, up (cm), size, tilt, roll, turn (degrees)
