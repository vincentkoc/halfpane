#include "speed.h"

#include <stdio.h>
#include <stdlib.h>
#include <time.h>

enum { TRIALS = 11, FRAMES = 4, STEPS = 6, SLOWER = 115 };

static const speed_page pages[] = {
    {15, 2, 0, 240, 240, 4, 0},  {19, 2, 0, 240, 240, 4, 0},  {16, 2, 0, 240, 240, 4, 0},  {17, 2, 1, 240, 240, 4, 0},
    {18, 2, 0, 240, 240, 4, 0},  {4, 2, 0, 240, 240, 4, 0},   {5, 2, 0, 240, 240, 4, 0},   {6, 2, 0, 240, 240, 4, 0},
    {2, 2, 1, 240, 240, 4, 0},   {3, 2, 2, 240, 240, 4, 0},   {0, 2, 0, 240, 240, 4, 0},   {8, 1, 0, 240, 240, 4, 0},
    {11, 2, 0, 240, 240, 4, 0},  {12, 2, 0, 240, 240, 4, 0},  {13, 2, 0, 240, 240, 4, 0},  {14, 2, 0, 240, 240, 4, 0},
    {20, 2, 0, 240, 240, 4, 0},  {21, 2, 1, 240, 240, 4, 0},  {22, 2, 0, 240, 240, 4, 0},  {102, 3, 0, 240, 240, 4, 0},
    {109, 3, 0, 240, 240, 4, 0}, {112, 3, 0, 240, 240, 4, 0}, {125, 3, 2, 240, 240, 4, 0}, {133, 3, 0, 240, 240, 4, 0},
    {8, 1, 0, 128, 64, 1, 0},    {1, 1, 0, 128, 64, 1, 0},    {8, 1, 0, 800, 480, 0, 7},   {18, 1, 0, 296, 128, 0, 7},
    {19, 1, 4, 800, 480, 7, 10}, {10, 1, 4, 800, 480, 7, 10}, {2, 1, 3, 250, 122, 6, 10},  {16, 1, 0, 400, 300, 2, 0},
    {4, 1, 0, 296, 128, 5, 7},
};
enum { PAGES = sizeof pages / sizeof *pages };

static uint8_t strip[240 * 2 * 24];
static uint32_t sum;
static bool summing;

static void receive(int x, int y, int w, int h, const uint8_t *px, size_t len, int plane) {
  const int at[] = {x, y, w, h, plane};
  if (!summing) return;
  for (int i = 0; i < 5; i++) sum = (sum ^ (uint32_t)at[i]) * 16777619u;
  for (size_t i = 0; i < len; i++) sum = (sum ^ px[i]) * 16777619u;
}

static double micros(void) {
  struct timespec t;
  clock_gettime(CLOCK_THREAD_CPUTIME_ID, &t);
  return (double)t.tv_sec * 1e6 + (double)t.tv_nsec / 1e3;
}

static int by_size(const void *a, const void *b) {
  double d = *(const double *)a - *(const double *)b;
  return d < 0 ? -1 : d > 0;
}

int main(void) {
  const speed_core *const cores[2] = {&speed_old, &speed_new};
  double total[2] = {0, 0};
  int changed = 0;
  printf("page        size    old us  [min-max]        new us  [min-max]\n");
  for (int p = 0; p < PAGES; p++) {
    double took[2][TRIALS];
    uint32_t sums[2];
    for (int i = 0; i < 2; i++) {
      sum = 2166136261u;
      summing = true;
      if (!cores[i]->open(&pages[p], strip, sizeof strip, receive)) return 2;
      for (int s = 0; s < STEPS; s++, cores[i]->step()) sum = (sum ^ (uint32_t)cores[i]->draw((uint32_t)s * 40000u)) * 16777619u;
      sums[i] = sum;
      summing = false;
      cores[i]->open(&pages[p], strip, sizeof strip, receive);
    }
    for (int t = 0; t < TRIALS; t++)
      for (int turn = 0; turn < 2; turn++) {
        int i = (t + turn) & 1;
        cores[i]->again();
        cores[i]->draw((uint32_t)t * 1000u);
        double start = micros();
        for (int n = 0; n < FRAMES; n++) {
          cores[i]->again();
          cores[i]->draw((uint32_t)t * 1000u);
        }
        took[i][t] = (micros() - start) / FRAMES;
      }
    for (int i = 0; i < 2; i++) {
      qsort(took[i], TRIALS, sizeof **took, by_size);
      total[i] += took[i][TRIALS / 2];
    }
    changed += sums[0] != sums[1];
    printf("%4d.%d  %4dx%-4d %8.0f  [%.0f-%.0f]  %8.0f  [%.0f-%.0f]  %.2fx%s\n", pages[p].scene, pages[p].format, pages[p].w,
           pages[p].h, took[0][TRIALS / 2], took[0][0], took[0][TRIALS - 1], took[1][TRIALS / 2], took[1][0],
           took[1][TRIALS - 1], took[0][TRIALS / 2] / took[1][TRIALS / 2], sums[0] == sums[1] ? "" : "  pixels changed");
  }
  printf("all %d pages: %.0f us, was %.0f. %.2fx. Pixels changed on %d.\n", PAGES, total[1], total[0], total[0] / total[1],
         changed);
  return total[1] * 100 > total[0] * SLOWER;
}
