#include <stdio.h>

#include "Halfpane.h"
#include "esp_timer.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

static uint32_t memory[512];
static uint8_t strip[37 * 16];

static void flush(void *user, const hp_rect *r, const uint8_t *px, size_t len, int plane) {
  uint32_t *bytes = user;
  *bytes += len;
}

void app_main(void) {
  static hp_ui ui;
  static uint32_t bytes;
  hp_panel panel = hp_panel_epd_296x128();
  panel.flush = flush;
  panel.user = &bytes;
  if (!hp_init(&ui, &panel, memory, sizeof memory, strip, sizeof strip)) return;
  for (int32_t level = 0;; level = (level + 5) % 105) {
    hp_begin(&ui, (uint32_t)(esp_timer_get_time() / 1000));
    hp_meter(&ui, "TANK", level, 0, 100, NULL);
    printf("result %d, %lu bytes sent\n", hp_end(&ui), (unsigned long)bytes);
    vTaskDelay(pdMS_TO_TICKS(1000));
  }
}
