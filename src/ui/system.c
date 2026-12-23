// ui/system.c: the Vita's side of the menus: fingers on the front screen, and the system's own yes / no window
static void maplog(const char *fmt, const char *a, const char *b);
typedef struct { int down, moved, tap; float x, y, x0, y0, dy; } Touch;      // screen pixels; tap = lifted this frame without having slid; dy = how far it slid this frame
static Touch g_tch; static int g_tch_wait = 1;      // g_tch_wait: a finger that was already down when the menu opened does nothing until it is lifted
static void touch_reset(void) { memset(&g_tch, 0, sizeof g_tch); g_tch_wait = 1; }
static void touch_poll(void) {
    SceTouchData d; memset(&d, 0, sizeof d); const int on = sceTouchPeek(SCE_TOUCH_PORT_FRONT, &d, 1) > 0 && d.reportNum > 0;
    Touch *t = &g_tch; t->tap = 0; t->dy = 0.0f;
    if (g_tch_wait) { if (!on) g_tch_wait = 0; return; }
    if (on) {      // (the panel counts 1920 x 1088)
        const float x = d.report[0].x * 0.5f, y = d.report[0].y * 0.5f;
        if (!t->down) { t->down = 1; t->moved = 0; t->x0 = x; t->y0 = y; } else t->dy = y - t->y;
        t->x = x; t->y = y; if (fabsf(x - t->x0) > 20.0f || fabsf(y - t->y0) > 20.0f) t->moved = 1;
    } else if (t->down) { t->down = 0; t->tap = !t->moved; }
}
// what can be touched on the page being drawn: each page lists its places again every frame
typedef struct { float x, y, w, h; int id; } Hit;
#define HIT_MAX 48
static Hit g_hit[HIT_MAX]; static int g_nhit;
static void hit_add(int id, float x, float y, float w, float h) { if (g_nhit < HIT_MAX) g_hit[g_nhit++] = (Hit){ x, y, w, h, id }; }
static int hit_at(float x, float y) { for (int i = 0; i < g_nhit; i++) { const Hit *h = &g_hit[i]; if (x >= h->x && x < h->x + h->w && y >= h->y && y < h->y + h->h) return h->id; } return -1; }

static void sysdlg_ready(void) {      // before the first system window: it takes the Vita's language and its confirm button
    static int done; if (done) return; done = 1;
    SceAppUtilInitParam ip; SceAppUtilBootParam bp; memset(&ip, 0, sizeof ip); memset(&bp, 0, sizeof bp); sceAppUtilInit(&ip, &bp);      // (an error if it was done before: harmless)
    SceCommonDialogConfigParam c; sceCommonDialogConfigParamInit(&c); int v;
    if (sceAppUtilSystemParamGetInt(SCE_SYSTEM_PARAM_ID_LANG, &v) >= 0) c.language = (SceSystemParamLang)v;
    if (sceAppUtilSystemParamGetInt(SCE_SYSTEM_PARAM_ID_ENTER_BUTTON, &v) >= 0) c.enterButtonAssign = (SceSystemParamEnterButtonAssign)v;
    sceCommonDialogSetConfigParam(&c);
}
static int ask_open(const char *text) {      // 1 = the window is on its way
    static char msg[256]; snprintf(msg, sizeof msg, "%s", text); sysdlg_ready();
    static SceMsgDialogUserMessageParam u; memset(&u, 0, sizeof u); u.buttonType = SCE_MSG_DIALOG_BUTTON_TYPE_YESNO; u.msg = (const SceChar8 *)msg;
    SceMsgDialogParam p; sceMsgDialogParamInit(&p); p.mode = SCE_MSG_DIALOG_MODE_USER_MSG; p.userMsgParam = &u;
    const int r = sceMsgDialogInit(&p); if (r < 0) { char t[64]; snprintf(t, sizeof t, "message window: cannot open, 0x%08X", (unsigned)r); maplog("%s%s", t, ""); }
    return r >= 0;
}
static int ask_done(void) {      // -1 = still open, 0 = no, 1 = yes
    if (sceMsgDialogGetStatus() == SCE_COMMON_DIALOG_STATUS_RUNNING) return -1;
    SceMsgDialogResult r; memset(&r, 0, sizeof r); const int e = sceMsgDialogGetResult(&r); sceMsgDialogTerm();
    return e >= 0 && r.result == SCE_COMMON_DIALOG_RESULT_OK && r.buttonId == SCE_MSG_DIALOG_BUTTON_ID_YES;
}
