// ui/lang.c: the language of the texts and their size
// The game keeps its English texts everywhere (saves, keys and voices are looked up by them); tr() swaps in the translation at the moment of drawing.
typedef struct { const char *en, *it; } TrPair;
#include "../tables/lang_it.c"
#define LANG_N ((int)(sizeof LANG_IT / sizeof *LANG_IT))
static int g_lang = 0;                                                     // 0 English, 1 Italian
static int g_txt_i = 1; static const float TXT_K[3] = { 1.0f, 1.35f, 1.7f };      // text size: dialogue, hints, messages, lists
static const char *const TXT_NAMES[3] = { "NORMAL", "LARGE", "HUGE" };
static float ts(float cap) { return cap * TXT_K[g_txt_i]; }
static float menu_zoom(void) { static const float K[3] = { 1.0f, 1.2f, 1.4f }; return K[g_txt_i]; }      // the shop and the Doll's menu grow as a whole (rows, icons, text); 1.4 is the most that fits above the buttons

static unsigned tr_hash(const char *s) { unsigned h = 2166136261u; while (*s) { h ^= (unsigned char)*s++; h *= 16777619u; } return h; }
#define TR_SLOTS 2048      // a power of two, well above twice LANG_N
static short tr_idx[TR_SLOTS];      // entry number + 1, 0 = free
static short tr_pat[LANG_N]; static int tr_npat = -1;      // the entries with %d / %s
static void tr_init(void) {
    tr_npat = 0;
    for (int i = 0; i < LANG_N; i++) {
        unsigned h = tr_hash(LANG_IT[i].en) & (TR_SLOTS - 1); while (tr_idx[h]) h = (h + 1) & (TR_SLOTS - 1); tr_idx[h] = (short)(i + 1);
        if (strchr(LANG_IT[i].en, '%')) tr_pat[tr_npat++] = (short)i;
    }
}
#define TR_CAPS 4
typedef struct { const char *p; int n; } TrCap;
static int tr_match(const char *pat, const char *s, TrCap *c, int nc) {      // does s fit the pattern? returns how many %d / %s it filled, or -1
    while (*pat) {
        if (pat[0] == '%' && pat[1] == '%') { if (*s != '%') return -1; pat += 2; s++; continue; }
        if (*pat == '%') {
            if (nc >= TR_CAPS) return -1;
            c[nc].p = s;
            if (pat[1] == 'd') { const char *q = s; if (*q == '-') q++; if (!isdigit((unsigned char)*q)) return -1; while (isdigit((unsigned char)*q)) q++; c[nc].n = (int)(q - s); return tr_match(pat + 2, q, c, nc + 1); }
            for (int n = 0;; n++) { c[nc].n = n; int r = tr_match(pat + 2, s + n, c, nc + 1); if (r >= 0) return r; if (!s[n]) return -1; }
        }
        if (*pat++ != *s++) return -1;
    }
    return *s ? -1 : nc;
}
static const char *tr(const char *s) {      // the text to show for s; s itself when there is no translation. A filled-in result stays valid for a while (128 texts): draw or copy it at once
    if (!g_lang || !s || !*s) return s;
    if (tr_npat < 0) tr_init();
    unsigned h = tr_hash(s);
    for (unsigned k = h & (TR_SLOTS - 1); tr_idx[k]; k = (k + 1) & (TR_SLOTS - 1)) if (!strcmp(LANG_IT[tr_idx[k] - 1].en, s)) return LANG_IT[tr_idx[k] - 1].it;
    static struct { unsigned h; char en[200], it[440]; } C[128]; size_t len = strlen(s);
    if (len >= sizeof C[0].en) return s;
    int slot = (int)(h >> 7 & 127);
    if (C[slot].h == h && !strcmp(C[slot].en, s)) return C[slot].it[0] ? C[slot].it : s;
    char out[440]; out[0] = 0;
    for (int i = 0; i < tr_npat && !out[0]; i++) {
        const TrPair *e = &LANG_IT[tr_pat[i]]; TrCap c[TR_CAPS]; int nc = tr_match(e->en, s, c, 0); if (nc < 0) continue;
        int o = 0, k = 0, known = 0;
        for (const char *q = e->en; *q; q++) { if (*q == '%') q++; else if (isalpha((unsigned char)*q)) known = 1; }      // a pattern that is all blanks and signs ("%s X%d") only counts if what it holds is known
        if (!strcmp(e->en, "%s X%d") || !strcmp(e->en, "%s spawn")) known = 0;
        for (const char *q = e->it; *q && o < (int)sizeof out - 1; q++) {
            if (*q != '%') { out[o++] = *q; continue; }
            q++; if (*q == '%') { out[o++] = '%'; continue; }
            char part[200]; snprintf(part, sizeof part, "%.*s", c[k].n, c[k].p); k++;
            const char *t = tr(part); if (t != part) known = 1;
            o += snprintf(out + o, sizeof out - (size_t)o, "%s", t); if (o > (int)sizeof out - 1) o = (int)sizeof out - 1;
        }
        out[o] = 0; if (!known) out[0] = 0;
    }
    C[slot].h = h; snprintf(C[slot].en, sizeof C[slot].en, "%s", s); snprintf(C[slot].it, sizeof C[slot].it, "%s", out);
    return out[0] ? C[slot].it : s;
}
// accented letters: UTF-8 "C3 xx". Returns the plain letter and which accent goes on it (1 grave, 2 acute), or 0 if it is not one of ours
static char ac_letter(unsigned char b, int *acc) {
    static const struct { unsigned char b; char c; char a; } A[] = { { 0xA0, 'a', 1 }, { 0xA8, 'e', 1 }, { 0xA9, 'e', 2 }, { 0xAC, 'i', 1 }, { 0xB2, 'o', 1 }, { 0xB9, 'u', 1 }, { 0x80, 'A', 1 }, { 0x88, 'E', 1 }, { 0x89, 'E', 2 }, { 0x8C, 'I', 1 }, { 0x92, 'O', 1 }, { 0x99, 'U', 1 } };
    for (unsigned i = 0; i < sizeof A / sizeof *A; i++) if (A[i].b == b) { *acc = A[i].a; return A[i].c; }
    return 0;
}
static void lang_save(void) { FILE *f = fopen("ux0:data/bbpsx/lang.txt", "w"); if (f) { fprintf(f, "%s\n", g_lang ? "it" : "en"); fclose(f); } }
static void txt_save(void) { FILE *f = fopen("ux0:data/bbpsx/textsize.txt", "w"); if (f) { fprintf(f, "%d\n", g_txt_i); fclose(f); } }
static void lang_load(void) {      // lang.txt (it / en), or the Vita's own language the first time; textsize.txt (0..2)
    char b[8] = ""; FILE *f = fopen("ux0:data/bbpsx/lang.txt", "r"); if (f) { if (fscanf(f, "%7s", b) != 1) b[0] = 0; fclose(f); }
    if (b[0]) g_lang = !strcasecmp(b, "it");
    else {
        SceAppUtilInitParam ip; SceAppUtilBootParam bp; memset(&ip, 0, sizeof ip); memset(&bp, 0, sizeof bp); sceAppUtilInit(&ip, &bp);
        int v = -1; if (sceAppUtilSystemParamGetInt(SCE_SYSTEM_PARAM_ID_LANG, &v) >= 0) g_lang = v == SCE_SYSTEM_PARAM_LANG_ITALIAN;
    }
    f = fopen("ux0:data/bbpsx/textsize.txt", "r"); if (f) { int v; if (fscanf(f, "%d", &v) == 1 && v >= 0 && v < 3) g_txt_i = v; fclose(f); }
}
