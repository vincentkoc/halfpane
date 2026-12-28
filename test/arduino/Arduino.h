#pragma once
#include <stdint.h>
#include <string.h>

#include <algorithm>

using std::max;
using std::min;

enum { LOW, HIGH };
enum { INPUT, OUTPUT, INPUT_PULLUP };

uint32_t millis();
void delay(uint32_t ms);
void pinMode(int pin, int mode);
int digitalRead(int pin);
