#define DISPLAY tft
static void drive() {
  press(NEXT, 60);
  press(OK, 60);
  press(NEXT, 60);
  press(OK, 60);
  check(target == 225, "the keys did not change TARGET");
}
