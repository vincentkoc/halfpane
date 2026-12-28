#define DISPLAY oled
static void drive() {
  press(BUTTON, 60);
  press(BUTTON, 700);
  press(BUTTON, 60);
  press(BUTTON, 700);
  check(cutoff != 64, "the button did not change CUTOFF");
}
