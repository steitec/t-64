// t-64: helpers for the menu text and the game autostart (GPL-3.0)
#ifndef TDECK_TEXTLOGIC_H
#define TDECK_TEXTLOGIC_H
#include <cstdint>

// ASCII -> C64 screen code of the upper/lower case character set
uint8_t asciiToScreencode(char c);

// PETSCII keys for the keyboard buffer ($0277, max. 10): lO"*",8,1 + RETURN
constexpr int AUTOSTART_LOAD_KEYS_LEN = 10;
const uint8_t *autostartLoadKeys();

// first row >= fromRow of a 40x25 screen (screen codes) starting with
// "READY.", or -1
int findReadyRow(const uint8_t *screen, int fromRow);

#endif // TDECK_TEXTLOGIC_H
