/* Debian 12 glibc 2.36 lacks strlcpy/strlcat (glibc >= 2.38 provides them). */
#include <stddef.h>
#include <string.h>
#if !defined(__GLIBC__) || (__GLIBC__ < 2) || (__GLIBC__ == 2 && __GLIBC_MINOR__ < 38)
static size_t strlcpy(char *dst, const char *src, size_t size) {
    size_t n = strlen(src);
    if (size) { size_t c = n < size - 1 ? n : size - 1; memcpy(dst, src, c); dst[c] = 0; }
    return n;
}
static size_t strlcat(char *dst, const char *src, size_t size) {
    size_t d = strlen(dst);
    return d + strlcpy(dst + d, src, size > d ? size - d : 0);
}
#endif
