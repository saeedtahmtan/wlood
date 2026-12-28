/* libfontconfig shim for Blood: dlopen("libfontconfig.so.1") and
 * resolve a family/weight/slant request to a font file (the way
 * labwc's fontconfig-based font handling does). All functions
 * fail soft (0) when libfontconfig is absent.
 * ABI: wlood_fc_match_file(family, len, weight, slant, out, cap)
 *   -> font index + 1 on success (0 = no match), path bytes
 *      (NUL within out) in the out buffer.
 * weight: FC_WEIGHT_REGULAR=80, FC_WEIGHT_BOLD=200.
 * slant:  FC_SLANT_ROMAN=100, FC_SLANT_ITALIC=110.
 */
#include <dlfcn.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

typedef void *(*pattern_create_fn)(void);
typedef int (*pattern_add_string_fn)(void *, const char *, const unsigned char *);
typedef int (*pattern_add_integer_fn)(void *, const char *, int);
typedef void *(*font_match_fn)(void *, void *, int *);
typedef int (*pattern_get_string_fn)(void *, const char *, int, char **);
typedef int (*pattern_get_integer_fn)(void *, const char *, int, int *);
typedef void (*pattern_destroy_fn)(void *);
typedef int (*init_fn)(void);

static void *g_lib;
static pattern_create_fn p_create;
static pattern_add_string_fn p_add_string;
static pattern_add_integer_fn p_add_integer;
static font_match_fn p_match;
static pattern_get_string_fn p_get_string;
static pattern_get_integer_fn p_get_integer;
static pattern_destroy_fn p_destroy;
static init_fn p_init;

static int load_lib(void) {
    if (p_match) return 1;
    g_lib = dlopen("libfontconfig.so.1", RTLD_NOW | RTLD_LOCAL);
    if (!g_lib) return 0;
    p_create = (pattern_create_fn)dlsym(g_lib, "FcPatternCreate");
    p_add_string = (pattern_add_string_fn)dlsym(g_lib, "FcPatternAddString");
    p_add_integer = (pattern_add_integer_fn)dlsym(g_lib, "FcPatternAddInteger");
    p_match = (font_match_fn)dlsym(g_lib, "FcFontMatch");
    p_get_string = (pattern_get_string_fn)dlsym(g_lib, "FcPatternGetString");
    p_get_integer = (pattern_get_integer_fn)dlsym(g_lib, "FcPatternGetInteger");
    p_destroy = (pattern_destroy_fn)dlsym(g_lib, "FcPatternDestroy");
    p_init = (init_fn)dlsym(g_lib, "FcInit");
    return p_create && p_add_string && p_add_integer && p_match &&
           p_get_string && p_get_integer && p_destroy;
}

unsigned long wlood_fc_match_file(const char *family, unsigned long family_len,
                                  int weight, int slant,
                                  unsigned char *out, unsigned long cap) {
    if (!load_lib() || cap == 0 || !out) return 0;
    if (p_init && !p_init()) return 0;
    char *fam = (char *)malloc(family_len + 1);
    if (!fam) return 0;
    memcpy(fam, family, family_len);
    fam[family_len] = '\0';
    void *pat = p_create();
    if (!pat) { free(fam); return 0; }
    p_add_string(pat, "family", (const unsigned char *)fam);
    p_add_integer(pat, "weight", weight);
    p_add_integer(pat, "slant", slant);
    free(fam);
    int result = 0;
    void *matched = p_match(NULL, pat, &result);
    p_destroy(pat);
    if (!matched) return 0;
    char *file = NULL;
    int index = 0;
    unsigned long ret = 0;
    if (p_get_string(matched, "file", 0, &file) == 0 && file) {
        size_t n = strlen(file);
        if (n >= cap) n = cap - 1;
        memcpy(out, file, n);
        out[n] = '\0';
        p_get_integer(matched, "index", 0, &index);
        ret = (unsigned long)(index + 1);
    }
    p_destroy(matched);
    return ret;
}
