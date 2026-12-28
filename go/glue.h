#ifndef BISTABLE_GLUE_H
#define BISTABLE_GLUE_H

#include "../src/bistable.h"

typedef struct {
  bi_ui ui;
  bi_panel panel;
} glue;

glue *glue_new(bi_panel panel, uintptr_t id, size_t mem_len, size_t strip_len);
void glue_free(glue *g);

extern void bistableFlush(uintptr_t id, int x, int y, int w, int h, void *px, int len, int plane);
extern void bistableRefresh(uintptr_t id, int x, int y, int w, int h, int mode);
extern int bistableBusy(uintptr_t id);

#endif
