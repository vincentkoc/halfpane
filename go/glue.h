#ifndef BISTABLE_GLUE_H
#define BISTABLE_GLUE_H

#include "../src/bistable_art.h"
#include "../src/bistable_hebrew.h"
#include "../src/bistable_icons.h"
#include "../src/bistable_smooth.h"

typedef struct {
  bi_ui ui;
  bi_panel panel;
  uint16_t palette[BI_INKS];
} glue;

glue *glue_new(const bi_panel *panel, uintptr_t id, size_t mem_len, size_t strip_len);
void glue_free(glue *g);
void glue_peek(const glue *g, bi_rect *cell);

extern void bistableFlush(uintptr_t id, int x, int y, int w, int h, void *px, int len, int plane);
extern void bistableRefresh(uintptr_t id, int x, int y, int w, int h, int mode);
extern int bistableBusy(uintptr_t id);
extern void bistableTell(uintptr_t id, void *about, char *said, int n);

void glue_listen(glue *g);

#endif
