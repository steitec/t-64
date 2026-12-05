// t-64: VIC-II sprite DMA sequencing per rasterline (GPL-3.0)
#include "SpriteDma.h"

void SpriteDma::reset() {
  for (uint8_t nr = 0; nr < 8; nr++) {
    dma[nr] = false;
    expandFlip[nr] = true;
    mcbase[nr] = 0;
    show[nr] = false;
    rows[nr] = 0;
  }
}

void SpriteDma::endOfLine(uint16_t raster, const uint8_t *vicreg) {
  uint8_t enabled = vicreg[0x15];
  uint8_t expandY = vicreg[0x17];
  for (uint8_t nr = 0; nr < 8; nr++) {
    uint8_t bit = 1 << nr;
    bool expanded = expandY & bit;
    // cycles 15/16: next row (every second line when Y-expanded)
    if (!expanded) {
      expandFlip[nr] = true;
    }
    if (dma[nr] && expandFlip[nr]) {
      mcbase[nr] += 3;
      if (mcbase[nr] >= 63) {
        dma[nr] = false;
      }
    }
    // cycle 55: toggle the expansion flip flop
    if (expanded) {
      expandFlip[nr] = !expandFlip[nr];
    }
    // cycles 55/56: start a sprite whose Y matches the rasterline
    if (!dma[nr] && (enabled & bit) &&
        vicreg[0x01 + nr * 2] == (uint8_t)(raster & 0xff)) {
      dma[nr] = true;
      mcbase[nr] = 0;
      if (expanded) {
        expandFlip[nr] = false;
      }
    }
    // cycle 58: fetch the row for the next rasterline
    show[nr] = dma[nr];
    rows[nr] = mcbase[nr] / 3;
  }
}
