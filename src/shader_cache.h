#ifndef SHADER_CACHE_H
#define SHADER_CACHE_H
// Compiled shaders are kept in ux0:data/bbpsx/shaders, one file per source text: compiling them on the Vita takes seconds each, reading them back does not.
// The file name is the hash of the source, so an edited shader is simply compiled again. Deleting the folder is always safe.
#include <vitaGL.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <psp2/io/stat.h>
#include <psp2/kernel/processmgr.h>
#define SHC_DIR "ux0:data/bbpsx/shaders"
#define SHC_MAGIC 0x31434853u      // "SHC1": change it if vitaGL's own binary layout changes
#define SHC_MAX (256 * 1024)
static int g_shc_hit, g_shc_miss; static unsigned g_shc_ms;      // for the log
static uint64_t shc_hash(const void *d, size_t n, uint64_t h) { const uint8_t *p = d; while (n--) { h ^= *p++; h *= 1099511628211ull; } return h; }
#define SHC_SEED 14695981039346656037ull
static int shc_load(GLuint sh, const char *path) {
    FILE *f = fopen(path, "rb"); if (!f) return 0;
    uint32_t h[2]; uint64_t sum; int ok = 0;
    if (fread(h, sizeof h, 1, f) == 1 && fread(&sum, sizeof sum, 1, f) == 1 && h[0] == SHC_MAGIC && h[1] > 0 && h[1] <= SHC_MAX) {
        void *b = malloc(h[1]);
        if (b && fread(b, 1, h[1], f) == h[1] && shc_hash(b, h[1], SHC_SEED) == sum) { glShaderBinary(1, &sh, 0, b, (GLsizei)h[1]); ok = 1; }      // the checksum keeps a half-written file away from the GPU
        free(b);
    }
    fclose(f); return ok;
}
static void shc_store(GLuint sh, const char *path) {
    void *b = malloc(SHC_MAX); if (!b) return;
    GLsizei n = 0; vglGetShaderBinary(sh, SHC_MAX, &n, b);
    if (n > 0 && n <= SHC_MAX) {
        sceIoMkdir(SHC_DIR, 0777); FILE *f = fopen(path, "wb");
        if (f) {
            uint32_t h[2] = { SHC_MAGIC, (uint32_t)n }; uint64_t sum = shc_hash(b, (size_t)n, SHC_SEED);
            int ok = fwrite(h, sizeof h, 1, f) == 1 && fwrite(&sum, sizeof sum, 1, f) == 1 && fwrite(b, 1, (size_t)n, f) == (size_t)n;
            if (fclose(f) != 0) ok = 0;
            if (!ok) remove(path);
        }
    }
    free(b);
}
static GLuint shader_make(GLenum type, const char *src) {      // a compiled shader, or 0 if the compiler refuses it
    uint64_t t0 = sceKernelGetProcessTimeWide(); GLuint sh = glCreateShader(type); GLint ok = 0; char path[96];
    snprintf(path, sizeof path, SHC_DIR "/%c%016llx.bin", type == GL_CG_VERTEX_SHADER_EXT ? 'v' : 'f', (unsigned long long)shc_hash(src, strlen(src), SHC_SEED));
    if (shc_load(sh, path)) { ok = 1; g_shc_hit++; }
    else {
        GLint n = (GLint)strlen(src); glShaderSource(sh, 1, &src, &n); glCompileShader(sh); glGetShaderiv(sh, GL_COMPILE_STATUS, &ok);
        g_shc_miss++; if (ok) shc_store(sh, path);
    }
    g_shc_ms += (unsigned)((sceKernelGetProcessTimeWide() - t0) / 1000ull);
    return ok ? sh : 0;
}
#endif
