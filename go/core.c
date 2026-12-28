#include "../src/bistable.c"
#include "../src/bistable_icons.c"
#include "../src/bistable_smooth.c"

#include <stdlib.h>

#include "glue.h"

static void flush(void *user, const bi_rect *r, const uint8_t *px, size_t len, int plane) {
  bistableFlush((uintptr_t)user, r->x, r->y, r->w, r->h, (void *)(uintptr_t)px, (int)len, plane);
}

static void refresh(void *user, const bi_rect *r, int mode) {
  bistableRefresh((uintptr_t)user, r->x, r->y, r->w, r->h, mode);
}

static bool busy(void *user) { return bistableBusy((uintptr_t)user) != 0; }

glue *glue_new(bi_panel panel, uintptr_t id, size_t mem_len, size_t strip_len) {
  glue *g = malloc(sizeof *g + mem_len + strip_len);
  if (!g) return NULL;
  g->panel = panel;
  g->panel.flush = flush;
  g->panel.refresh = refresh;
  g->panel.busy = busy;
  g->panel.user = (void *)id;
  uint8_t *mem = (uint8_t *)(g + 1);
  if (bi_init(&g->ui, &g->panel, mem, mem_len, mem + mem_len, strip_len)) return g;
  free(g);
  return NULL;
}

void glue_free(glue *g) { free(g); }
