// t-64: builds the cartridge object for a parsed .crt image (GPL-3.0)
#include "CartFactory.h"
#include "EasyFlashCart.h"
#include "SimpleCarts.h"

std::unique_ptr<Cartridge> createCartridge(const CrtImage &img, std::string &err) {
  switch (img.hwType) {
  case 0: return std::unique_ptr<Cartridge>(new NormalCart(img));
  case 5: return std::unique_ptr<Cartridge>(new OceanCart(img));
  case 19: return std::unique_ptr<Cartridge>(new MagicDeskCart(img));
  case 32: return std::unique_ptr<Cartridge>(new EasyFlashCart(img));
  }
  err = "unsupported cartridge type " + std::to_string(img.hwType);
  return nullptr;
}
