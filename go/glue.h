#ifndef HALFPANE_GLUE_H
#define HALFPANE_GLUE_H

#include "../src/halfpane_art.h"
#include "../src/halfpane_icons.h"
#include "../src/halfpane_smooth.h"

typedef struct {
  hp_ui ui;
  hp_panel panel;
  uint16_t palette[HP_INKS];
} glue;

glue *glue_new(const hp_panel *panel, uintptr_t id, size_t mem_len, size_t strip_len);
void glue_free(glue *g);
void glue_peek(const glue *g, hp_rect *cell);

extern void halfpaneFlush(uintptr_t id, int x, int y, int w, int h, void *px, int len, int plane);
extern void halfpaneRefresh(uintptr_t id, int x, int y, int w, int h, int mode);
extern int halfpaneBusy(uintptr_t id);
extern void halfpaneTell(uintptr_t id, void *about, char *said, int n);

void glue_listen(glue *g);

#endif
