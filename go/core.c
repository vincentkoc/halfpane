#include "../src/bistable.c"
#include "../src/bistable_art.c"
#include "../src/bistable_hebrew.c"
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

static void listen(void *user, const bi_about *about) {
  char said[128];
  int n = (int)bi_say(about, said, sizeof said);
  bistableTell((uintptr_t)user, (void *)(uintptr_t)about, said, n);
}

void glue_listen(glue *g) { g->panel.tell = listen; }

glue *glue_new(const bi_panel *panel, uintptr_t id, size_t mem_len, size_t strip_len) {
  glue *g = malloc(sizeof *g + mem_len + strip_len);
  if (!g) return NULL;
  g->panel = *panel;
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

void glue_peek(const glue *g, bi_rect *cell) { *cell = bi_peek(&g->ui); }

#ifdef __xtensa__
/* TinyGo's ESP32 targets link with --wrap=malloc and --wrap=free, and leave the wrappers to its Wi-Fi package. */
void *__real_malloc(size_t size);
void __real_free(void *block);
__attribute__((weak)) void *__wrap_malloc(size_t size) { return __real_malloc(size); }
__attribute__((weak)) void __wrap_free(void *block) { __real_free(block); }
#endif
