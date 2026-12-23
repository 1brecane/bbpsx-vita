// ui/pause.c: the START menu: equipment, items, status, system. Screen pixels; the buttons are read in main.c, the fingers here
enum { HIT_TAB = 60, HIT_CAT = 70, HIT_SLOT = 200, HIT_CELL = 300 };      // the pages at the top right; item categories; equipment slots (row * 10 + column); the item grid
#define PS_S 76.0f      /* a slot, and the step from one to the next */
#define PS_P 86.0f
#define PS_DX 588.0f      /* the description on the right */
#define PS_DW 340.0f
static int g_rst_conf;      // (defined with the graphics settings)
static int g_ps_vis = 3, g_ps_top, g_ps_page;      // the list as drawn: rows shown, first one; and which page it was
static const char *ps_place(const char *m) {      // the map as the Status page names it
    static const char *N[][2] = { { "huntersdream", "Hunter's Dream" }, { "huntersworkshop", "Hunter's Workshop" }, { "backstreets", "Back Streets" }, { "boulderbridge", "Boulder Bridge" }, { "cliniccourtyard", "Clinic Courtyard" }, { "de_basement", "Basement" }, { "de_firstfloor", "First Floor" }, { "de_operatingroom", "Operating Room" },
        { "drydock", "Dry Dock" }, { "drydockchannel", "Dry Dock" }, { "fountainplaza", "Fountain Plaza" }, { "ge_parta", "Gilbert Estate" }, { "ge_partb", "Gilbert Estate" }, { "greatbridgeexterior", "Great Bridge Exterior" }, { "junction", "Sewers" }, { "pigarena", "Sewers" }, { "poisonchannel", "Sewers" }, { "sewershortcut", "Sewers" }, { "upperchannel", "Sewers" }, { "rabiddogalley", "Rabid Dog Alley" }, { "streets1", "Yharnam Streets" } };
    const char *n = wm_nice(m); for (unsigned i = 0; !n && i < sizeof N / sizeof *N; i++) if (!strcasecmp(m, N[i][0])) n = N[i][1];
    return n ? n : m;
}
static void ps_text(const char *t, float x, float yc, float cap, float maxw, int tone) { char b[128]; mn_tc(t, b, sizeof b); ti_text(b, x, yc, fb_fit(b, cap, maxw), tone, 1.0f); }
static void ps_open(int scr) { g_mn_scr = scr; g_mn_assign = -1; g_inv_tab = g_inv_sel = 0; g_sys_sel = g_sys_conf = g_rst_conf = g_sys_pg = 0; if (!scr && g_mn_row < 1) g_mn_row = 1; }
static void ps_page(const char *title) {      // the world dimmed, the title, and the four pages (touch one, or D-pad up from the slots)
    static const char *P[4] = { "EQUIPMENT", "ITEMS", "STATUS", "SYSTEM" };
    ti_rect(0, 0, (float)RES_W, (float)RES_H, 0.015f, 0.015f, 0.03f, 0.84f); ti_title(title, 1.0f);
    float x = RES_W - 32.0f;
    for (int i = 3; i >= 0; i--) { char b[48]; mn_tc(P[i], b, sizeof b); const float cap = fminf(ti_cap() * 0.72f, 14.0f), w = ti_width(b, cap); const int here = i == g_mn_scr && g_mn_assign < 0, on = !g_mn_scr && !g_mn_row && i == g_mn_col + 1;
        x -= w; if (on) ti_mark(x - 12.0f, 30.0f, w + 24.0f, 36.0f, 1.0f); ti_text(b, x, 48.0f, cap, on ? 1 : here ? 2 : 3, 1.0f); if (here) ti_rect(x, 64.0f, w, 2.0f, 0.93f, 0.81f, 0.55f, 0.9f);
        hit_add(HIT_TAB + i, x - 14.0f, 20.0f, w + 28.0f, 56.0f); x -= 28.0f; }
}
static void ps_desc(const char *head, const char *name, const char *sub, const char *desc) {
    ti_rect(PS_DX, 96.0f, PS_DW, 386.0f, 0.03f, 0.03f, 0.05f, 0.62f); const float x = PS_DX + 20.0f, w = PS_DW - 40.0f; float y = 122.0f;
    if (head[0]) { ps_text(head, x, y, 11.5f, w, 3); y += 30.0f; }
    ps_text(name, x, y, 18.0f, w, 2); y += 30.0f; if (sub[0]) { ps_text(sub, x, y, 12.5f, w, 0); y += 24.0f; }
    ti_rect(x, y - 4.0f, w, 1.0f, 0.78f, 0.69f, 0.48f, 0.5f); mn_lines(desc, x, y + 12.0f, 12.0f, 20.5f, w, 470.0f - (y + 12.0f));
}
static void ps_art(const UiTex *t, const char *abbr, float x, float y) { if (t) ic_quad(t, x + 9.0f, y + 9.0f, PS_S - 18.0f, PS_S - 18.0f); else fb_run(abbr, x + 9.0f, y + PS_S * 0.5f - 6.0f, fb_fit(abbr, 13.0f, PS_S - 18.0f), 0.95f, 0.9f, 0.75f, 1.0f, 1); }
static void ps_count(int n, float x, float y) { char b[12]; snprintf(b, sizeof b, "%d", n); ti_text(b, x + PS_S - 7.0f - ti_width(b, 12.0f), y + PS_S - 13.0f, 12.0f, 1, 1.0f); }
static void inv_draw_equip(int vials, int bullets) {
    static const int NC[4] = { 3, 4, 2, 6 }; char sub[40] = "";
    ps_page("INVENTORY");
    ps_text("RIGHT HAND", TI_X, 106.0f, 11.5f, 2 * PS_P - 10.0f, 3); ps_text("LEFT HAND", TI_X + 2 * PS_P + 20.0f, 106.0f, 11.5f, 2 * PS_P - 10.0f, 3); ps_text("ATTIRE", TI_X, 236.0f, 11.5f, 300.0f, 3); ps_text("QUICK ITEMS", TI_X, 366.0f, 11.5f, 300.0f, 3);
    for (int r = 1; r < 4; r++) for (int c = 0; c < NC[r]; c++) {
        const float x = TI_X + c * PS_P + (r == 1 && c > 1 ? 20.0f : 0.0f), y = 122.0f + (r - 1) * 130.0f; const int sel = r == g_mn_row && c == g_mn_col; int used = 0;
        mn_slot(x, y, PS_S, sel); glEnable(GL_TEXTURE_2D); hit_add(HIT_SLOT + r * 10 + c, x - 5.0f, y - 5.0f, PS_P, PS_P);
        if (r == 1) { const int w = g_eq[c]; if (w >= 0 && w < NWPN) ps_art(ICON_WPN[w] ? ic_get(ICON_WPN[w]) : NULL, WPN[w].abbr, x, y); else slot_hint(c < 2 ? "T_IconCateg_RWeap" : "T_IconCateg_LWeap", x, y, PS_S); used = c == g_eq_r || c == g_eq_l; }      // (an empty slot shows, dimmed, what kind of thing goes in it)
        else if (r == 2) { const char *n = c ? ICON_BODY[g_att[1]] : ICON_HAT[g_att[0]]; ps_art(n ? ic_get(n) : NULL, c ? ATT_BODY_A[g_att[1]] : ATT_HAT_A[g_att[0]], x, y); }
        else { InvRow q; if (quick_row(g_quick[c], vials, bullets, &q)) { inv_slot_icon(&q, x, y, PS_S); ps_count(q.n, x, y); } else slot_hint("T_IconCateg_Cons", x, y, PS_S); used = c == g_quick_sel; }
        if (used) ti_rect(x + 6.0f, y + PS_S - 5.0f, PS_S - 12.0f, 2.5f, 0.95f, 0.8f, 0.4f, 1.0f);      // in the hand now / the one D-pad up uses
    }
    if (g_mn_row == 0) ps_desc("MENU", MN_TOP[g_mn_col], "", MN_TOP_D[g_mn_col]);
    else if (g_mn_row == 1) { const int w = g_eq[g_mn_col]; ps_desc(MN_WPN_S[g_mn_col], w >= 0 ? WPN[w].name : "EMPTY", "", w >= 0 ? WPN[w].desc : "Press {X} to choose a weapon for this slot.\n{D-PAD RIGHT} and {D-PAD LEFT} swap your hands in the field."); }
    else if (g_mn_row == 2) ps_desc(MN_ATT_S[g_mn_col], g_mn_col ? ATT_BODY_N[g_att[1]] : ATT_HAT_N[g_att[0]], "", "What your hunter wears.\nPress {X} to change it.");
    else { InvRow q; if (quick_row(g_quick[g_mn_col], vials, bullets, &q)) { snprintf(sub, sizeof sub, "HELD %d", q.n); ps_desc("QUICK ITEM", q.label, sub, inv_desc(&q)); } else ps_desc("QUICK ITEM", "EMPTY", "", "Press {X} to choose an item for this slot.\n{D-PAD UP} in the field uses the selected quick item.\nTap it twice to cycle."); }
    ti_band(g_mn_row ? "CHANGE" : "SELECT", "CLOSE", 1.0f);
}
static void inv_draw_items(int vials, int bullets) {
    const int as = g_mn_assign; InvRow rows[MAX_INV + 3]; const int n = inv_rows(rows, g_inv_tab, vials, bullets, as >= 10 ? as : (as >= 0 ? 1 : 0));
    if (g_inv_sel >= n) g_inv_sel = n > 0 ? n - 1 : 0;
    ps_page(as >= 20 ? "CHOOSE ATTIRE" : as >= 10 ? "CHOOSE A WEAPON" : as >= 0 ? "CHOOSE AN ITEM" : "ITEMS");
    float gy = 104.0f; g_ps_vis = 4;
    if (as < 0) { gy = 194.0f; g_ps_vis = 3;
        for (int t = 0; t < INV_TABS; t++) { const float S = 54.0f, x = TI_X + t * 64.0f, y = 96.0f; const int on = t == g_inv_tab; hit_add(HIT_CAT + t, x - 5.0f, y - 6.0f, 64.0f, 68.0f);
            mn_slot(x, y, S, on); glEnable(GL_TEXTURE_2D); const UiTex *p = ic_get(INV_TAB_ICON[t]); if (!p) p = t == 1 ? ic_get("T_KeyBasement") : (t == 2 ? ic_find("shard") : NULL);
            if (p) { ic_quad(p, x + 6, y + 6, S - 12, S - 12); if (!on) ti_rect(x + 6, y + 6, S - 12, S - 12, 0.04f, 0.03f, 0.03f, 0.5f); }
            else if (t == 0) ui_quad("T_IconBloodVial", x + 7, y + 7, S - 14, S - 14, 1.0f, 1, 1, 1, on ? 1.0f : 0.5f);
            else { static const char *A[INV_TABS] = { "", "KEY", "STN", "R", "L", "ATT" }; fb_run(A[t], x + 8.0f, y + S * 0.5f - 6.0f, fb_fit(A[t], 12.0f, S - 16.0f), 0.9f, 0.82f, 0.62f, on ? 1.0f : 0.5f, 1); } }
        ps_text(INV_TAB_NAME[g_inv_tab], TI_X, 173.0f, 13.0f, 400.0f, 2); }
    const int all = n > 0 ? (n - 1) / INV_COLS + 1 : 1, sr = g_inv_sel / INV_COLS; int top = g_ps_top;      // scrolls only as far as the picked row needs
    if (top > sr) top = sr; if (top < sr - g_ps_vis + 1) top = sr - g_ps_vis + 1; if (top > all - g_ps_vis) top = all - g_ps_vis; if (top < 0) top = 0; g_ps_top = top;
    for (int r = 0; r < g_ps_vis; r++) for (int c = 0; c < INV_COLS; c++) { const int i = (top + r) * INV_COLS + c; const float x = TI_X + c * PS_P, y = gy + r * PS_P;
        mn_slot(x, y, PS_S, i == g_inv_sel && n > 0); if (i >= n) continue;
        const InvRow *q = &rows[i]; glEnable(GL_TEXTURE_2D); hit_add(HIT_CELL + i, x - 5.0f, y - 5.0f, PS_P, PS_P);
        if (q->kind == 3) fb_run("None", x + 9.0f, y + PS_S * 0.5f - 6.0f, fb_fit("None", 12.0f, PS_S - 18.0f), 0.8f, 0.74f, 0.6f, 1.0f, 1);
        else if (q->kind == 4) ps_art(ic_row(q), WPN[atoi(q->key)].abbr, x, y);
        else if (q->kind == 5) ps_art(ic_row(q), (as == 20 || q->cat == 20 ? ATT_HAT_A : ATT_BODY_A)[atoi(q->key)], x, y);
        else { inv_slot_icon(q, x, y, PS_S); if (q->kind || q->n > 1) ps_count(q->n, x, y); } }
    if (all > g_ps_vis) { const float h = g_ps_vis * PS_P - 10.0f, x = TI_X + INV_COLS * PS_P + 2.0f; ti_rect(x, gy, 3.0f, h, 1.0f, 1.0f, 1.0f, 0.12f); ti_rect(x, gy + h * top / all, 3.0f, h * g_ps_vis / all, 0.93f, 0.81f, 0.55f, 0.9f); }
    int kind = -1;
    if (g_inv_sel < n) { const InvRow *q = &rows[g_inv_sel]; char sub[24] = ""; kind = q->kind; if (kind < 3) snprintf(sub, sizeof sub, "HELD %d", q->n); ps_desc("", q->label, sub, inv_desc(q)); } else ps_desc("", "NOTHING HERE", "", "");
    float x = ti_band(as >= 0 ? "EQUIP" : kind == 1 ? "USE" : NULL, "BACK", 1.0f);
    if (as < 0) { char t[32], b[48]; mn_tc("CATEGORY", t, sizeof t); snprintf(b, sizeof b, "{L1} {R1}  %s", t); ti_text(b, x, RES_H - TI_BAND * 0.5f, fminf(ts(12.0f), 17.0f), 0, 1.0f); }
}
static void ps_line(const char *l, const char *v, float x, float yc, float w, float cap) {
    char a[64], b[64]; mn_tc(l, a, sizeof a); if (v[0] == '\1') snprintf(b, sizeof b, "%s", v + 1); else mn_tc(v, b, sizeof b); const float vw = ti_width(b, cap);
    ti_text(a, x, yc, fb_fit(a, cap, w - vw - 16.0f), 0, 1.0f); ti_text(b, x + w - vw, yc, cap, 1, 1.0f); ti_rect(x, yc + 21.0f, w, 1.0f, 0.78f, 0.69f, 0.48f, 0.22f);
}
static void inv_draw_status(void) {
    static const char *SN[6] = { "VITALITY", "ENDURANCE", "STRENGTH", "SKILL", "BLOODTINGE", "ARCANE" }; char b[48];
    snprintf(b, sizeof b, "\1%s", g_look.name); ps_page(g_look.name[0] ? b : "STATUS"); const float cap = fminf(ti_cap() * 0.85f, 16.0f);
    ti_rect(TI_X - 16.0f, 96.0f, 520.0f, 386.0f, 0.03f, 0.03f, 0.05f, 0.62f); ti_rect(PS_DX - 28.0f, 96.0f, PS_DW + 28.0f, 386.0f, 0.03f, 0.03f, 0.05f, 0.62f);
    for (int i = 0; i < 7; i++) { snprintf(b, sizeof b, "\1%s", g_stat_v[i]); ps_line(g_stat_l[i], i == 6 ? ps_place(g_stat_v[i]) : b, TI_X, 128.0f + i * 50.0f, 488.0f, cap); }
    snprintf(b, sizeof b, "\1%d", stat_level()); ps_line("LEVEL", b, PS_DX - 8.0f, 128.0f, PS_DW - 12.0f, cap);
    for (int i = 0; i < 6; i++) { snprintf(b, sizeof b, "\1%d", g_stat[i]); ps_line(SN[i], b, PS_DX - 8.0f, 178.0f + i * 50.0f, PS_DW - 12.0f, cap); }
    ti_band(NULL, "BACK", 1.0f);
}
static int ps_arrows(int row) { return strstr(g_sys_txt[SYS_MAP[row]], "<>") != NULL; }
static void inv_draw_system(void) {
    const int vis = g_ps_vis = 7; const float step = 54.0f, w = 872.0f, cap = ti_cap(), vc = cap * 0.72f; int top = g_ps_top; ps_page(g_sys_pg == 2 ? "EDITORS" : g_sys_pg ? "ADVANCED DISPLAY" : "SYSTEM");
    if (top > g_sys_sel) top = g_sys_sel; if (top < g_sys_sel - vis + 1) top = g_sys_sel - vis + 1; if (top > SYS_N - vis) top = SYS_N - vis; if (top < 0) top = 0; g_ps_top = top;
    ti_rect(TI_X - 16.0f, 100.0f, w + 16.0f, vis * step + 4.0f, 0.03f, 0.03f, 0.05f, 0.62f);
    for (int r = 0; r < vis && top + r < SYS_N; r++) { const int i = top + r, sel = i == g_sys_sel; const float yc = 129.0f + r * step; char t[96], v[64] = "", b[72] = ""; float vw = 0.0f;
        mn_tc(g_sys_txt[SYS_MAP[i]], t, sizeof t); const int ar = ps_arrows(i); char *q = strstr(t, "<>"); if (q) *q = 0;      // "LABEL  VALUE  <>": the value goes to the right end of the row
        for (int k = (int)strlen(t); k > 0 && t[k - 1] == ' '; ) t[--k] = 0;
        if ((q = strstr(t, "  "))) { *q = 0; q += 2; while (*q == ' ') q++; snprintf(v, sizeof v, "%s", q); v[0] = (char)toupper((unsigned char)v[0]); }
        if (sel) ti_mark(TI_X - 16.0f, yc - 24.0f, w + 16.0f, 48.0f, 1.0f);
        if (v[0]) { snprintf(b, sizeof b, ar ? "<  %s  >" : "%s", v); vw = ti_width(b, vc); ti_text(b, TI_X + w - 16.0f - vw, yc, vc, sel ? 2 : 3, 1.0f); if (ar) hit_add(HIT_LESS + r, TI_X + w - 40.0f - vw, yc - step * 0.5f, vw * 0.5f + 24.0f, step); vw += 24.0f; }
        hit_add(r, TI_X - 16.0f, yc - step * 0.5f, w + 16.0f, step); ti_text(t, TI_X, yc, fb_fit(t, cap, w - 16.0f - vw), sel, 1.0f); }
    { const float h = vis * step + 4.0f, x = TI_X + w + 8.0f; ti_rect(x, 100.0f, 3.0f, h, 1.0f, 1.0f, 1.0f, 0.12f); ti_rect(x, 100.0f + h * top / SYS_N, 3.0f, h * fminf(vis, SYS_N) / SYS_N, 0.93f, 0.81f, 0.55f, 0.9f); }
    ti_band(ps_arrows(g_sys_sel) ? "CHANGE" : "SELECT", "BACK", 1.0f);
}
static void inv_draw(int vials, int bullets) {
    static int was = -1; const int now = g_mn_scr * 1000 + (g_mn_scr == 1 ? g_inv_tab * 50 + g_mn_assign + 1 : g_sys_pg); if (now != was) g_ps_top = 0; was = g_ps_page = now;
    const float hk = hud_k; hud_k = 1.0f; g_nhit = 0; glEnable(GL_TEXTURE_2D); glEnableClientState(GL_TEXTURE_COORD_ARRAY);
    if (g_mn_scr == 1) inv_draw_items(vials, bullets); else if (g_mn_scr == 2) inv_draw_status(); else if (g_mn_scr == 3) inv_draw_system(); else inv_draw_equip(vials, bullets);
    hud_k = hk; glDisable(GL_TEXTURE_2D);
}
static unsigned inv_touch(int vials, int bullets) {      // the fingers on the page as it was last drawn: moves the choice, and returns the button a touch stands for
    static int seen = -1, page = -1; static float slid; touch_poll(); const Touch *t = &g_tch; const int grid = g_mn_scr == 1, sys = g_mn_scr == 3;
    if (page != g_ps_page) { page = g_ps_page; seen = -1; } if (!t->down) slid = 0.0f; if (!t->down && !t->tap) return 0;
    const int h = hit_at(t->x, t->y);
    if (t->moved && (grid || sys)) {      // sliding moves the list with the finger, row by row; the choice stays on a row that can be seen
        const float step = grid ? PS_P : 54.0f; int d = 0, n = SYS_N, c = 1; slid += t->dy; while (slid <= -step) { slid += step; d++; } while (slid >= step) { slid -= step; d--; }
        if (!d) return 0;
        if (grid) { InvRow r[MAX_INV + 3]; n = inv_rows(r, g_inv_tab, vials, bullets, g_mn_assign >= 10 ? g_mn_assign : (g_mn_assign >= 0 ? 1 : 0)); c = INV_COLS; }
        const int all = (n + c - 1) / c; int *s = grid ? &g_inv_sel : &g_sys_sel, top = g_ps_top + d; if (top > all - g_ps_vis) top = all - g_ps_vis; if (top < 0) top = 0;
        const int old = *s; while (*s / c < top) *s += c; while (*s / c > top + g_ps_vis - 1) *s -= c; if (*s >= n) *s = n > 0 ? n - 1 : 0;
        g_ps_top = top; if (*s != old) g_sys_conf = g_rst_conf = 0; seen = -1; return 0; }
    if (h < 0 || t->moved) return 0;
    if (!g_mn_scr && h >= HIT_SLOT && h < HIT_CELL) { g_mn_row = (h - HIT_SLOT) / 10; g_mn_col = (h - HIT_SLOT) % 10; }
    else if (grid && h >= HIT_CELL) g_inv_sel = h - HIT_CELL;
    else if (sys && (h < 20 || (h >= HIT_LESS && h < HIT_TAB))) { const int s = g_ps_top + (h >= HIT_LESS ? h - HIT_LESS : h); if (s != g_sys_sel) { g_sys_sel = s; g_sys_conf = g_rst_conf = 0; } }
    if (!t->tap) return 0;
    if (h == HIT_BACK) return SCE_CTRL_CIRCLE;
    if (h == HIT_OK) return sys && ps_arrows(g_sys_sel) ? SCE_CTRL_RIGHT : SCE_CTRL_CROSS;
    if (h >= HIT_TAB && h < HIT_TAB + 4) { ps_open(h - HIT_TAB); return 0; }
    if (h >= HIT_CAT && h < HIT_CAT + INV_TABS) { g_inv_tab = h - HIT_CAT; g_inv_sel = 0; return 0; }
    if (sys) return h >= HIT_LESS ? SCE_CTRL_LEFT : ps_arrows(g_sys_sel) ? SCE_CTRL_RIGHT : SCE_CTRL_CROSS;
    if (!g_mn_scr) { const int again = h == seen; seen = h; return again && h >= HIT_SLOT ? SCE_CTRL_CROSS : 0; }      // slots and items: the first touch shows what it is, the second uses it
    if (grid && h >= HIT_CELL) { const int again = h == seen; seen = h; return again ? SCE_CTRL_CROSS : 0; }
    return 0;
}
