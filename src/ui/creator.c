// ui/creator.c: the character creator, shown before a new hunter's opening scene (and from the title menu, to change a hunter's look)
typedef struct { const char *name, *desc; int stat[6], echoes; } Origin;
static const Origin ORIGINS[] = {      // the original's; stats: vitality, endurance, strength, skill, bloodtinge, arcane
    { "MILQUETOAST", "Ordinary, happy upbringing. All attributes average.", { 11, 10, 12, 10, 9, 8 }, 300 },
    { "LONE SURVIVOR", "Lone survivor of lost hamlet. High life essence and vigor.", { 14, 11, 11, 10, 7, 7 }, 420 },
    { "TROUBLED CHILDHOOD", "Suffered misfortune in youth. Highly resilient as a result.", { 9, 14, 9, 13, 6, 9 }, 360 },
    { "VIOLENT PAST", "Terribly violent past. Rash, but stronger for it.", { 12, 11, 15, 9, 6, 7 }, 180 },
    { "PROFESSIONAL", "Born specialist, fit for sleuthing or academia.", { 9, 12, 9, 15, 7, 8 }, 240 },
    { "MILITARY VETERAN", "Experienced in war. A soldier with strength and skill.", { 10, 10, 14, 13, 7, 6 }, 320 },
    { "NOBLE SCION", "Scion to a respectable line with faith in your pedigree.", { 7, 8, 9, 13, 14, 9 }, 540 },
    { "CRUEL FATE", "Faced terrible hardships, but now confident in your purpose.", { 10, 12, 10, 9, 5, 14 }, 500 },
    { "WASTE OF SKIN", "You are nothing. Talentless. You shouldn't have been born.", { 10, 9, 10, 9, 7, 9 }, 10 },
};
#define N_ORIGIN ((int)(sizeof ORIGINS / sizeof *ORIGINS))
enum { CR_NAME, CR_ORIGIN, CR_HEAD, CR_FACE, CR_HAIR, CR_HCOL, CR_SKIN, CR_BUILD, CR_DONE, CR_N };
static const char *CR_L[CR_N] = { "NAME", "ORIGIN", "HEAD TYPE", "FACE TYPE", "HAIR TYPE", "HAIR COLOR", "SKIN COLOR", "BODY TYPE", "" };
static const char *NAME_KEYS[5] = { "ABCDEFGHIJKLM", "NOPQRSTUVWXYZ", "abcdefghijklm", "nopqrstuvwxyz", "0123456789 -'" };
#define NAME_MAX 14

// ---- the name is typed on the Vita's own keyboard (the letter grid below is only used if it cannot be opened)
static SceWChar16 g_ime_title[SCE_IME_DIALOG_MAX_TITLE_LENGTH], g_ime_start[NAME_MAX + 1], g_ime_text[NAME_MAX + 1];
static void ime_from_utf8(const char *s, SceWChar16 *d, int cap) {
    int n = 0;
    while (*s && n < cap - 1) { unsigned c = (unsigned char)*s++; if (c >= 0xC0 && c < 0xE0 && (*s & 0xC0) == 0x80) c = (c & 0x1F) << 6 | (*s++ & 0x3F); d[n++] = (SceWChar16)c; }
    d[n] = 0;
}
static void ime_to_name(const SceWChar16 *s, char *d, size_t cap) {      // keeps what the game's font can draw; other accents lose the accent; no spaces at either end
    static const struct { SceWChar16 a, b; char c; } PLAIN[] = { { 0xC0, 0xC5, 'A' }, { 0xC7, 0xC7, 'C' }, { 0xC8, 0xCB, 'E' }, { 0xCC, 0xCF, 'I' }, { 0xD1, 0xD1, 'N' }, { 0xD2, 0xD6, 'O' }, { 0xD9, 0xDC, 'U' }, { 0xDD, 0xDD, 'Y' },
        { 0xE0, 0xE5, 'a' }, { 0xE7, 0xE7, 'c' }, { 0xE8, 0xEB, 'e' }, { 0xEC, 0xEF, 'i' }, { 0xF1, 0xF1, 'n' }, { 0xF2, 0xF6, 'o' }, { 0xF9, 0xFC, 'u' }, { 0xFD, 0xFD, 'y' }, { 0xFF, 0xFF, 'y' }, { 0x2018, 0x2019, '\'' } };
    size_t n = 0; int acc;
    for (; *s && n + 3 < cap; s++) {
        const SceWChar16 c = *s;
        if (c >= 0xC0 && c <= 0xFF && ac_letter((unsigned char)(0x80 | (c & 0x3F)), &acc)) { d[n++] = (char)0xC3; d[n++] = (char)(0x80 | (c & 0x3F)); continue; }
        if (c >= 32 && c < 127) { if (c != '{' && c != '}' && !(c == ' ' && !n)) d[n++] = (char)c; continue; }      // (braces are button pictures in the game's texts)
        for (unsigned i = 0; i < sizeof PLAIN / sizeof *PLAIN; i++) if (c >= PLAIN[i].a && c <= PLAIN[i].b) { d[n++] = PLAIN[i].c; break; }
    }
    while (n && d[n - 1] == ' ') n--;
    d[n] = 0;
}
static int ime_open(void) {      // 1 = the keyboard is on its way
    static int ready; char t[64];
    if (!ready) {
        SceAppUtilInitParam ip; SceAppUtilBootParam bp; memset(&ip, 0, sizeof ip); memset(&bp, 0, sizeof bp); sceAppUtilInit(&ip, &bp);      // (an error if it was done before: harmless)
        SceCommonDialogConfigParam c; sceCommonDialogConfigParamInit(&c); int v;
        if (sceAppUtilSystemParamGetInt(SCE_SYSTEM_PARAM_ID_LANG, &v) >= 0) c.language = (SceSystemParamLang)v;
        if (sceAppUtilSystemParamGetInt(SCE_SYSTEM_PARAM_ID_ENTER_BUTTON, &v) >= 0) c.enterButtonAssign = (SceSystemParamEnterButtonAssign)v;
        sceCommonDialogSetConfigParam(&c); ready = 1;
    }
    mn_tc("HUNTER'S NAME", t, sizeof t); ime_from_utf8(t, g_ime_title, SCE_IME_DIALOG_MAX_TITLE_LENGTH);
    ime_from_utf8(g_look.name, g_ime_start, NAME_MAX + 1); memset(g_ime_text, 0, sizeof g_ime_text);
    SceImeDialogParam p; sceImeDialogParamInit(&p);
    p.type = SCE_IME_TYPE_DEFAULT; p.dialogMode = SCE_IME_DIALOG_DIALOG_MODE_WITH_CANCEL; p.textBoxMode = SCE_IME_DIALOG_TEXTBOX_MODE_WITH_CLEAR;
    p.title = g_ime_title; p.maxTextLength = NAME_MAX; p.initialText = g_ime_start; p.inputTextBuffer = g_ime_text;
    const int r = sceImeDialogInit(&p); if (r < 0) { snprintf(t, sizeof t, "keyboard: cannot open, 0x%08X", (unsigned)r); maplog("%s%s", t, ""); }
    return r >= 0;
}
static int ime_done(void) {      // 1 = it has closed (and the name is taken over, unless it was cancelled or left empty)
    if (sceImeDialogGetStatus() == SCE_COMMON_DIALOG_STATUS_RUNNING) return 0;
    SceImeDialogResult r; memset(&r, 0, sizeof r); sceImeDialogGetResult(&r); sceImeDialogTerm();
    if (r.button == SCE_IME_DIALOG_BUTTON_ENTER) { char n[sizeof g_look.name]; ime_to_name(g_ime_text, n, sizeof n); if (n[0]) snprintf(g_look.name, sizeof g_look.name, "%s", n); }
    return 1;
}

static int cr_step(int v, int d, int n) { return (v + d + n) % n; }
static void cr_change(int row, int d) {
    Look *L = &g_look;
    switch (row) {
        case CR_ORIGIN: L->origin = cr_step(L->origin, d, N_ORIGIN); return;
        case CR_HEAD: L->head = cr_step(L->head, d, 2); break;
        case CR_FACE: L->face = cr_step(L->face, d, 2); break;
        case CR_HAIR: L->hair = cr_step(L->hair, d, 3); break;
        case CR_HCOL: L->hcol = cr_step(L->hcol, d, N_HCOL); break;
        case CR_SKIN: L->skin = cr_step(L->skin, d, N_SKIN); break;
        case CR_BUILD: L->build += d; if (L->build < -3) L->build = -3; if (L->build > 3) L->build = 3; return;
        default: return;
    }
    if (row != CR_HEAD && row != CR_HAIR) look_apply();      // (those two only choose which meshes are drawn)
}
// the Hunter, turned by `turn`, in the right half of the screen; zoom 0 = all of him, 1 = his head
static void cr_draw_hunter(const PS1Shader *ps, int anim, float t, float turn, float zoom) {
    const float n = g_near, top = n * tanf(14.0f * 0.0174533f), side = top * (float)RES_W / (float)RES_H;
    float P[16], V[16], pv[16]; frustum_mat(P, -side, side, -top, top, n, 80.0f); P[8] -= 0.46f;      // (moved to the right)
    const float dist = 4.6f - 3.1f * zoom, ez = 0.92f + 0.54f * zoom; look_at_mat(V, dist, 0.0f, ez, -1.0f, 0.0f, 0.0f); mat_mul(pv, P, V);
    if (g_lowfb) { glBindFramebuffer(GL_FRAMEBUFFER, g_fbo); glViewport(0, 0, g_r3w, g_r3h); }
    glClearColor(0.045f, 0.045f, 0.055f, 1.0f); glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT); glEnable(GL_DEPTH_TEST); glDisable(GL_BLEND);
    glUseProgram(ps->prog); glUniform1i(ps->tex, 0); glUniform4f(ps->fogColor, 0.045f, 0.045f, 0.055f, 0.0f); glUniform2f(ps->fogRange, 0.0f, 0.0f); glUniform2f(ps->snapHalf, 0.0f, 0.0f); glUniform1f(ps->alphaCut, 0.33f);
    glEnableVertexAttribArray(0); glEnableVertexAttribArray(1);
    hunter_pose(anim, t, -1, 0.0f, 0.0f); hunter_skin(); draw_hunter_ps1(ps, pv, 0.0f, 0.0f, 0.0f, turn);
    glDisableVertexAttribArray(0); glDisableVertexAttribArray(1); glUseProgram(0);
    if (g_lowfb) lowres_present();
}
static void cr_text(const char *s, float x, float y, float cap, int on) { if (on) fb_draw(s, x, y, cap, 1.0f, 0.97f, 0.86f, 1.0f, 1); else fb_draw(s, x, y, cap, 0.72f, 0.7f, 0.66f, 0.95f, 1); }
static void cr_value(int row, char *b, size_t n) {
    char t[48] = "";
    switch (row) {
        case CR_NAME: snprintf(b, n, "%s", g_look.name[0] ? g_look.name : "-"); return;
        case CR_ORIGIN: mn_tc(ORIGINS[g_look.origin].name, b, (int)n); return;
        case CR_HCOL: mn_tc(HCOL_N[g_look.hcol], b, (int)n); return;
        case CR_HEAD: mn_tc(g_look.head ? "BARE FACE" : "WITH SCARF", b, (int)n); return;
        case CR_FACE: mn_tc(g_look.face ? "OLD" : "YOUNG", b, (int)n); return;
        case CR_HAIR: snprintf(t, sizeof t, "%d / 3", g_look.hair + 1); break;
        case CR_SKIN: snprintf(t, sizeof t, "%d / %d", g_look.skin + 1, N_SKIN); break;
        case CR_BUILD: snprintf(t, sizeof t, "%+d", g_look.build); if (!g_look.build) snprintf(t, sizeof t, "0"); break;
    }
    snprintf(b, n, "%s", t);
}
static void cr_origin_box(float x, float y, float w) {      // what the chosen origin gives
    static const char *SN[6] = { "VITALITY", "ENDURANCE", "STRENGTH", "SKILL", "BLOODTINGE", "ARCANE" };
    const Origin *o = &ORIGINS[g_look.origin]; char b[64]; const float cap = 13.0f; int lvl = -50; for (int i = 0; i < 6; i++) lvl += o->stat[i];
    mn_lines(o->desc, x, y, 15.0f, 21.0f, w, 44.0f); y += 48.0f;
    for (int i = 0; i < 8; i++) {
        float cx = x + (float)(i % 2) * (w * 0.5f + 8.0f), cy = y + (float)(i / 2) * 20.0f, cw = w * 0.5f - 8.0f;
        mn_tc(i < 6 ? SN[i] : i == 6 ? "LEVEL" : "BLOOD ECHOES", b, sizeof b); fb_draw(b, cx, cy, fb_fit(b, cap, cw - 44.0f), 0.78f, 0.72f, 0.58f, 1.0f, 1);
        snprintf(b, sizeof b, "%d", i < 6 ? o->stat[i] : i == 6 ? lvl : o->echoes); fb_draw(b, cx + cw - fb_draw(b, 0, 0, cap, 0, 0, 0, 0, 0), cy, cap, 0.97f, 0.92f, 0.78f, 1.0f, 1);
    }
}
static void cr_name_grid(int kx, int ky, float x, float y, float w) {      // the letters to pick from
    const float cw = w / 13.0f, ch = 30.0f;
    glDisable(GL_TEXTURE_2D); hud_rect(x - 10.0f, y - 12.0f, w + 20.0f, 5.0f * ch + 14.0f, 0.0f, 0.0f, 0.0f, 0.6f);
    for (int r = 0; r < 5; r++) for (int c = 0; c < 13; c++) {
        char b[2] = { NAME_KEYS[r][c], 0 }; float cx = x + c * cw, cy = y + r * ch; const char *s = b[0] == ' ' ? "_" : b;
        if (r == ky && c == kx) mn_bar(cx, cy - 6.0f, cw, ch - 3.0f);
        glEnable(GL_TEXTURE_2D); cr_text(s, cx + (cw - fb_draw(s, 0, 0, 16.0f, 0, 0, 0, 0, 0)) * 0.5f, cy, 16.0f, r == ky && c == kx);
    }
}
static void cr_draw_menu(const int *rows, int n, int sel, int typing, int kx, int ky, int fresh) {
    glDisable(GL_DEPTH_TEST); glDisable(GL_FOG); glDisable(GL_ALPHA_TEST); glEnable(GL_TEXTURE_2D); glEnable(GL_BLEND); glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    glMatrixMode(GL_PROJECTION); glPushMatrix(); glLoadIdentity(); glOrthof(0, RES_W, RES_H, 0, -1, 1); glMatrixMode(GL_MODELVIEW); glPushMatrix(); glLoadIdentity();
    glBindBuffer(GL_ARRAY_BUFFER, 0); glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, 0); glEnableClientState(GL_VERTEX_ARRAY); glEnableClientState(GL_TEXTURE_COORD_ARRAY);
    const float hk = hud_k; hud_k = 1.0f;
    const float x = 48.0f, w = 430.0f, step = 31.0f; float y = 72.0f; char b[160];
    glDisable(GL_TEXTURE_2D); hud_rect(x - 20.0f, 0.0f, w + 40.0f, (float)RES_H, 0.0f, 0.0f, 0.0f, 0.45f); glEnable(GL_TEXTURE_2D);
    mn_tc(fresh ? "CREATE YOUR HUNTER" : "CHANGE APPEARANCE", b, sizeof b); fb_draw(b, x, 24.0f, 22.0f, 0.95f, 0.88f, 0.7f, 1.0f, 1);
    glDisable(GL_TEXTURE_2D); hud_rect(x, 54.0f, w, 1.0f, 0.75f, 0.66f, 0.45f, 0.7f);
    const float cap = fminf(ts(15.0f), 18.0f);
    for (int i = 0; i < n; i++, y += step) {
        const int r = rows[i], on = i == sel && !typing;
        if (on || (typing && r == CR_NAME)) mn_bar(x - 8.0f, y - 7.0f, w + 16.0f, step - 3.0f);
        glEnable(GL_TEXTURE_2D);
        if (r == CR_DONE) { mn_tc(fresh ? "BEGIN THE HUNT" : "SAVE AND CONTINUE", b, sizeof b); cr_text(b, x, y, cap, on); continue; }
        mn_tc(CR_L[r], b, sizeof b); cr_text(b, x, y, cap, on);
        cr_value(r, b, sizeof b); if (typing && r == CR_NAME) snprintf(b, sizeof b, "%s_", g_look.name);
        float c = cap, tw = fb_draw(b, 0, 0, c, 0, 0, 0, 0, 0); const float room = w * 0.52f; if (tw > room) { c *= room / tw; tw = room; }
        const float vx = x + w - 20.0f - tw; cr_text(b, vx, y, c, on);
        if (r == CR_HCOL || r == CR_SKIN) { const uint8_t *q = r == CR_SKIN ? SKIN_RGB[g_look.skin] : HAIR_RGB[g_look.hcol]; glDisable(GL_TEXTURE_2D); hud_rect(vx - 32.0f, y, 22.0f, cap, q[0] / 255.0f, q[1] / 255.0f, q[2] / 255.0f, 1.0f); glEnable(GL_TEXTURE_2D); }
        if (on && r != CR_NAME) { cr_text("<", vx - (r == CR_HCOL || r == CR_SKIN ? 50.0f : 20.0f), y, cap, 1); cr_text(">", x + w - 12.0f, y, cap, 1); }
    }
    if (typing) cr_name_grid(kx, ky, x, y + 10.0f, w); else if (fresh) cr_origin_box(x, y + 8.0f, w);
    glEnable(GL_TEXTURE_2D);
    mn_tc(typing ? "X  ADD      {SQUARE}  DELETE      {START}  DONE" : fresh ? "{D-PAD LEFT}{D-PAD RIGHT}  CHANGE      X  SELECT      L1 R1  TURN      {SQUARE}  HAT" : "{D-PAD LEFT}{D-PAD RIGHT}  CHANGE      X  SELECT      L1 R1  TURN      {SQUARE}  HAT      O  BACK", b, sizeof b);
    { const float hc = fb_fit(b, ts(12.0f), (float)RES_W - 60.0f); fb_draw(b, ((float)RES_W - fb_draw(b, 0, 0, hc, 0, 0, 0, 0, 0)) * 0.5f, (float)RES_H - 28.0f, hc, 0.85f, 0.85f, 0.88f, 0.95f, 1); }
    hud_k = hk; glPopMatrix(); glMatrixMode(GL_PROJECTION); glPopMatrix(); glMatrixMode(GL_MODELVIEW);
    glColor4f(1, 1, 1, 1); glDisable(GL_BLEND); glEnable(GL_DEPTH_TEST); glEnable(GL_FOG); glEnable(GL_ALPHA_TEST);
}
static void creator_run(const PS1Shader *ps, int fresh) {      // fresh: a new hunter, who also picks a name's worth of past (origin); else only the look
    int rows[CR_N], n = 0;
    for (int r = 0; r < CR_N; r++) if ((r != CR_ORIGIN || fresh) && (g_look_ok || r < CR_HEAD || r > CR_SKIN)) rows[n++] = r;
    const Look before = g_look; const int att0 = g_att[0], hide_wpn = g_hide_wpn, hide_w = HUNT.hide_w, pistol = HUNT.show_pistol; Char *cur = CUR;
    CUR = &HUNT; g_hide_wpn = 1; HUNT.hide_w = 1; HUNT.show_pistol = 0; if (g_look_ok) g_att[0] = HAT_NONE;
    if (!g_look.name[0] && fresh) snprintf(g_look.name, sizeof g_look.name, "Hunter");
    int anim = hunter_anim_find("Hunter_Idle"), sel = 0, typing = 0, ime = 0, kx = 0, ky = 0; if (anim < 0) anim = 0;
    float t = 0.0f, turn = 0.35f, zoom = 0.0f, rep = 0.0f; unsigned prev = 0xffffffffu, held = 0; uint64_t last = sceKernelGetProcessTimeWide();
    for (;;) {
        SceCtrlData pad; sceCtrlPeekBufferPositive(0, &pad, 1);
        const uint64_t now = sceKernelGetProcessTimeWide(); float dt = (float)(now - last) * 1e-6f; last = now; if (dt > 0.1f) dt = 0.1f; t += dt;
        unsigned btn = pad.buttons;      // the left stick works like the d-pad
        if (pad.ly < 60) btn |= SCE_CTRL_UP; if (pad.ly > 196) btn |= SCE_CTRL_DOWN; if (pad.lx < 60) btn |= SCE_CTRL_LEFT; if (pad.lx > 196) btn |= SCE_CTRL_RIGHT;
        unsigned p = btn & ~prev; prev = btn;
        const unsigned dirs = SCE_CTRL_UP | SCE_CTRL_DOWN | SCE_CTRL_LEFT | SCE_CTRL_RIGHT;      // a direction held down repeats
        if ((btn & dirs) != held) { held = btn & dirs; rep = 0.4f; } else if (held && (rep -= dt) <= 0.0f) { rep = 0.12f; p |= held; }
        if (ime) btn = p = 0, pad.rx = 128;
        if (btn & SCE_CTRL_LTRIGGER) turn -= 2.2f * dt; if (btn & SCE_CTRL_RTRIGGER) turn += 2.2f * dt;
        if (abs(pad.rx - 128) > 40) turn += (float)(pad.rx - 128) / 128.0f * 2.6f * dt;
        const int row = rows[sel], dx = ((p & SCE_CTRL_RIGHT) != 0) - ((p & SCE_CTRL_LEFT) != 0), dy = ((p & SCE_CTRL_DOWN) != 0) - ((p & SCE_CTRL_UP) != 0);
        if (ime) { if (ime_done()) { ime = 0; prev = 0xffffffffu; } }      // the keyboard has the buttons; the press that closes it does nothing here
        else if (typing) {
            size_t len = strlen(g_look.name); kx = cr_step(kx, dx, 13); ky = cr_step(ky, dy, 5);
            if ((p & SCE_CTRL_CROSS) && len < NAME_MAX) { g_look.name[len] = NAME_KEYS[ky][kx]; g_look.name[len + 1] = 0; }
            if ((p & SCE_CTRL_SQUARE) && len) { do g_look.name[--len] = 0; while (len && (unsigned char)g_look.name[len - 1] == 0xC3); }
            if (p & (SCE_CTRL_START | SCE_CTRL_CIRCLE)) {      // no spaces at either end
                char *q = g_look.name; while (*q == ' ') q++; memmove(g_look.name, q, strlen(q) + 1);
                for (len = strlen(g_look.name); len && g_look.name[len - 1] == ' '; len--) g_look.name[len - 1] = 0;
                typing = 0; }
        } else {
            sel = cr_step(sel, dy, n); if (dx) cr_change(row, dx);
            if ((p & SCE_CTRL_SQUARE) && g_look_ok) g_att[0] = g_att[0] == HAT_NONE ? att0 : HAT_NONE;
            if ((p & SCE_CTRL_CIRCLE) && !fresh) { g_look = before; look_apply(); break; }
            if (p & SCE_CTRL_START) sel = n - 1;
            else if (p & SCE_CTRL_CROSS) { if (row == CR_DONE) { look_save(); break; } if (row == CR_NAME) { if (ime_open()) ime = 1; else typing = 1; } else cr_change(row, 1); }
        }
        const float want = rows[sel] >= CR_HEAD && rows[sel] <= CR_SKIN ? 1.0f : 0.0f; zoom += (want - zoom) * fminf(1.0f, dt * 6.0f);
        cr_draw_hunter(ps, anim, t, turn, zoom); cr_draw_menu(rows, n, sel, typing, kx, ky, fresh); vglSwapBuffers(ime ? GL_TRUE : GL_FALSE);      // GL_TRUE: the system draws its keyboard on top
    }
    g_att[0] = att0; g_hide_wpn = hide_wpn; HUNT.hide_w = hide_w; HUNT.show_pistol = pistol; CUR = cur;
    if (fresh) { const Origin *o = &ORIGINS[g_look.origin]; memcpy(g_stat, o->stat, sizeof g_stat); stats_apply(); g_echoes = o->echoes; }
    { char m[96]; snprintf(m, sizeof m, "creator: head %d face %d hair %d/%d skin %d build %d origin %d", g_look.head, g_look.face, g_look.hair, g_look.hcol, g_look.skin, g_look.build, g_look.origin); maplog("%s%s", m, ""); }
    SceCtrlData pad; do { sceCtrlPeekBufferPositive(0, &pad, 1); } while (pad.buttons & (SCE_CTRL_CROSS | SCE_CTRL_CIRCLE | SCE_CTRL_START));      // the same press must not skip the opening scene
}
