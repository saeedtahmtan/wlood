/* FreeType shim for Blood: dlopen("libfreetype.so.6") for glyph
 * rasterization (our own text rendering, no Cairo/Pango).
 * Handles cross the FFI boundary as opaque pointers (u64).
 * All functions fail soft (0) when libfreetype is absent.
 * ABI mirrors native/xkb.c: handles as u64, buffers as
 * (ptr, len) slice pairs from the Blood side.
 */
#include <dlfcn.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

#include <ft2build.h>
#include FT_FREETYPE_H

static void *g_lib;
static int (*p_init)(FT_Library *);
static int (*p_new_face)(FT_Library, const char *, long, FT_Face *);
static int (*p_set_size)(FT_Face, unsigned int, unsigned int);
static int (*p_load_char)(FT_Face, unsigned long, int);
static void (*p_done_face)(FT_Face);
static int (*p_done)(FT_Library);

static int load_lib(void) {
    if (p_init) return 1;
    g_lib = dlopen("libfreetype.so.6", RTLD_NOW | RTLD_LOCAL);
    if (!g_lib) return 0;
    p_init = (int (*)(FT_Library *))dlsym(g_lib, "FT_Init_FreeType");
    p_new_face = (int (*)(FT_Library, const char *, long, FT_Face *))dlsym(g_lib, "FT_New_Face");
    p_set_size = (int (*)(FT_Face, unsigned int, unsigned int))dlsym(g_lib, "FT_Set_Pixel_Sizes");
    p_load_char = (int (*)(FT_Face, unsigned long, int))dlsym(g_lib, "FT_Load_Char");
    p_done_face = (void (*)(FT_Face))dlsym(g_lib, "FT_Done_Face");
    p_done = (int (*)(FT_Library))dlsym(g_lib, "FT_Done_FreeType");
    return p_init && p_new_face && p_set_size && p_load_char;
}

unsigned long wlood_ft_init(void) {
    if (!load_lib()) return 0;
    FT_Library lib = NULL;
    if (p_init(&lib) != 0) return 0;
    return (unsigned long)(uintptr_t)lib;
}

unsigned long wlood_ft_new_face(unsigned long lib, const char *path,
                                unsigned long path_len, long index) {
    if (!load_lib() || !lib) return 0;
    char *copy = (char *)malloc(path_len + 1);
    if (!copy) return 0;
    memcpy(copy, path, path_len);
    copy[path_len] = '\0';
    FT_Face face = NULL;
    int err = p_new_face((FT_Library)(uintptr_t)lib, copy, index, &face);
    free(copy);
    if (err != 0) return 0;
    return (unsigned long)(uintptr_t)face;
}

int wlood_ft_set_size(unsigned long face, long px) {
    if (!load_lib() || !face || px <= 0) return 0;
    return p_set_size((FT_Face)(uintptr_t)face, 0, (unsigned int)px) == 0;
}

int wlood_ft_load(unsigned long face, unsigned long cp) {
    if (!load_lib() || !face) return 0;
    /* FT_LOAD_RENDER = 0x4 */
    return p_load_char((FT_Face)(uintptr_t)face, cp, 0x4) == 0;
}

long wlood_ft_glyph_width(unsigned long face) {
    if (!face) return 0;
    return (long)((FT_Face)(uintptr_t)face)->glyph->bitmap.width;
}

long wlood_ft_glyph_rows(unsigned long face) {
    if (!face) return 0;
    return (long)((FT_Face)(uintptr_t)face)->glyph->bitmap.rows;
}

long wlood_ft_glyph_left(unsigned long face) {
    if (!face) return 0;
    return (long)((FT_Face)(uintptr_t)face)->glyph->bitmap_left;
}

long wlood_ft_glyph_top(unsigned long face) {
    if (!face) return 0;
    return (long)((FT_Face)(uintptr_t)face)->glyph->bitmap_top;
}

long wlood_ft_glyph_advance(unsigned long face) {
    if (!face) return 0;
    return (long)(((FT_Face)(uintptr_t)face)->glyph->advance.x >> 6);
}

unsigned long wlood_ft_copy_bitmap(unsigned long face, unsigned char *out,
                                   unsigned long cap) {
    if (!face || !out || cap == 0) return 0;
    FT_Face f = (FT_Face)(uintptr_t)face;
    unsigned int w = f->glyph->bitmap.width;
    unsigned int rows = f->glyph->bitmap.rows;
    int pitch = f->glyph->bitmap.pitch;
    unsigned char *buf = f->glyph->bitmap.buffer;
    if (!buf || w == 0 || rows == 0) return 0;
    unsigned long want = (unsigned long)w * rows;
    if (want > cap) want = cap;
    unsigned long done = 0;
    unsigned int astep = pitch < 0 ? (unsigned int)(-pitch) : (unsigned int)pitch;
    for (unsigned int r = 0; r < rows; r++) {
        const unsigned char *row = buf + (size_t)r * astep;
        unsigned long take = w;
        if (done + take > want) take = want - done;
        memcpy(out + done, row, take);
        done += take;
        if (done >= want) break;
    }
    return done;
}

void wlood_ft_done_face(unsigned long face) {
    if (load_lib() && face && p_done_face)
        p_done_face((FT_Face)(uintptr_t)face);
}

void wlood_ft_done(unsigned long lib) {
    if (load_lib() && lib && p_done)
        p_done((FT_Library)(uintptr_t)lib);
}
