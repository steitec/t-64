// t-64: VIC-II sprite DMA sequencing per rasterline (GPL-3.0)
#ifndef VIC_SPRITEDMA_H
#define VIC_SPRITEDMA_H
#include <cstdint>

// Like the real VIC-II: a sprite starts when it is enabled and its Y register
// matches the rasterline, and then runs through all its 21 rows (42 when
// Y-expanded), whatever the Y register says afterwards. Multiplexers rely on
// this: they move a sprite down for the next part while it is still drawn.
class SpriteDma {
public:
  void reset();
  // End of rasterline `raster` (VIC cycles 15..58): advances the running
  // sprites, starts sprites whose Y matches, and latches what rasterline
  // raster + 1 shows. vicreg is the VIC register file ($d000..).
  void endOfLine(uint16_t raster, const uint8_t *vicreg);
  bool shown(uint8_t nr) const { return show[nr]; }
  uint8_t row(uint8_t nr) const { return rows[nr]; } // 0..20

private:
  bool dma[8] = {};
  bool expandFlip[8] = {};
  uint8_t mcbase[8] = {};
  bool show[8] = {};
  uint8_t rows[8] = {};
};

#endif // VIC_SPRITEDMA_H
