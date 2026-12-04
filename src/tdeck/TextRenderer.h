// t-64: 40x25 text screen with the C64 character set for the menu (GPL-3.0)
#ifndef TDECK_TEXTRENDERER_H
#define TDECK_TEXTRENDERER_H
#ifdef BOARD_T_DECK
#include <cstdint>
class DisplayDriver;

class TextRenderer {
public:
  bool begin(DisplayDriver *display, const uint8_t *charrom);
  void clear(uint8_t bg);
  // ASCII text; reverse = inverted colours (selection bar)
  void text(int col, int row, const char *s, uint8_t fg, uint8_t bg,
            bool reverse = false);
  void flush(uint8_t frameColor);

private:
  DisplayDriver *display = nullptr;
  const uint8_t *font = nullptr; // upper/lower case set (charrom + 0x800)
  uint8_t *bitmap = nullptr;     // 320x200 colour indices
};
#endif
#endif // TDECK_TEXTRENDERER_H
