// t-64: 40x25 text screen with the C64 character set for the menu (GPL-3.0)
#include "../Config.h"
#ifdef BOARD_T_DECK
#include "TextRenderer.h"
#include "../display/DisplayDriver.h"
#include "SerialUpload.h"
#include "logic/TextLogic.h"
#include <cstring>
#include <esp_heap_caps.h>

bool TextRenderer::begin(DisplayDriver *d, const uint8_t *charrom) {
  display = d;
  font = charrom + 0x800;
  if (!bitmap) {
    bitmap = (uint8_t *)heap_caps_malloc(320 * 200, MALLOC_CAP_SPIRAM);
  }
  return bitmap != nullptr;
}

void TextRenderer::clear(uint8_t bg) { memset(bitmap, bg & 15, 320 * 200); }

void TextRenderer::text(int col, int row, const char *s, uint8_t fg,
                        uint8_t bg, bool reverse) {
  if (row < 0 || row >= 25) {
    return;
  }
  for (; *s && col < 40; s++, col++) {
    if (col < 0) {
      continue;
    }
    const uint8_t *glyph = font + asciiToScreencode(*s) * 8;
    for (int y = 0; y < 8; y++) {
      uint8_t bits = glyph[y];
      if (reverse) {
        bits = ~bits;
      }
      uint8_t *px = bitmap + (row * 8 + y) * 320 + col * 8;
      for (int x = 0; x < 8; x++) {
        px[x] = (bits & (0x80 >> x)) ? (fg & 15) : (bg & 15);
      }
    }
  }
}

void TextRenderer::flush(uint8_t frameColor) {
  display->drawBitmap(bitmap);
  display->drawFrame(frameColor & 15);
  setScreenshotSource(bitmap, frameColor);
}
#endif
