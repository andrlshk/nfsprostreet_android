#include "recomp_types.h"
#include <stddef.h>

static recomp_ehframe_t *g_eh_top = NULL;

void recomp_eh_push(recomp_ehframe_t *f) {
    if (!f) return;
    f->prev = g_eh_top;
    g_eh_top = f;
}

void recomp_eh_pop(recomp_ehframe_t *f) {
    if (!f) return;
    if (g_eh_top == f) {
        g_eh_top = f->prev;
    }
}
