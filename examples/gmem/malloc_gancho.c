/* malloc_gancho.c — interposición de malloc para la sonda G5 (SOLO en la
 * compilación sin sanitizers: ASan/UBSan traen su propio allocator).
 *
 * Define malloc/calloc/realloc/free en el ejecutable: glibc deja que el
 * símbolo del ejecutable gane la interposición, así TODAS las llamadas
 * (incluidas las de gmem si las hubiera) pasan por aquí y se cuentan.
 */
#include <stddef.h>

extern size_t g5_mallocs; /* contador de la sonda */

void* __libc_malloc(size_t);
void __libc_free(void*);
void* __libc_calloc(size_t, size_t);
void* __libc_realloc(void*, size_t);

void* malloc(size_t n) {
    g5_mallocs++;
    return __libc_malloc(n);
}

void free(void* p) { __libc_free(p); }

void* calloc(size_t a, size_t b) {
    g5_mallocs++;
    return __libc_calloc(a, b);
}

void* realloc(void* p, size_t n) {
    if (!p) g5_mallocs++;
    return __libc_realloc(p, n);
}
