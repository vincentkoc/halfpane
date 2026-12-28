#pragma once
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

enum { CARD = 100 };

typedef void (*speed_flush)(int x, int y, int w, int h, const uint8_t *px, size_t len, int plane);

typedef struct {
  int scene, zoom, look, w, h, format, flags;
} speed_page;

typedef struct {
  bool (*open)(const speed_page *page, uint8_t *strip, size_t len, speed_flush to);
  int (*draw)(uint32_t now);
  void (*again)(void);
  void (*step)(void);
} speed_core;

extern const speed_core speed_old, speed_new;
