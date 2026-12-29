#define DISPLAY epd
static void drive() {
  for (int i = 0; i < 30; i++) {
    run(61000);
    check(!epd.powered, "the panel was left powered");
  }
  check(history[47] == 1240 && history[18] == 1240, "samples were lost");
  check(epd.fulls > 0 && epd.partials > 0, "both kinds of refresh should happen");
}
