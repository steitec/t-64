// t-64: loads .crt cartridges, their .sav and .t64 tapes from the SD card (GPL-3.0)
#include "../Config.h"
#ifdef BOARD_T_DECK
#include "CartStore.h"
#include "../cart/CartFactory.h"
#include "../cart/Crc32.h"
#include "../cart/CrtFile.h"
#include "../cart/SavFile.h"
#include "../platform/PlatformManager.h"
#include <Arduino.h>
#include <SD.h>
#include <new>

namespace {
const char *TAG = "CartStore";

struct Lock {
  Lock() { PlatformManager::getInstance().lock(portMAX_DELAY); }
  ~Lock() { PlatformManager::getInstance().unlock(); }
};

std::string path(const std::string &name) {
  std::string d = std::string("/") + Config::PATH;
  if (d.back() != '/') {
    d += '/';
  }
  return d + name;
}

// whole file into out; false if missing, too big or unreadable
bool readFile(const std::string &p, std::vector<uint8_t> &out) {
  Lock l;
  File f = SD.open(p.c_str(), FILE_READ);
  if (!f) {
    return false;
  }
  size_t size = f.size();
  if (!crtFileSizeOk(size)) {
    f.close();
    return false;
  }
  out.resize(size);
  size_t got = f.read(out.data(), size);
  f.close();
  return got == size;
}

bool applySav(const std::string &p, Cartridge &c, uint16_t hwType, uint32_t crc) {
  std::vector<uint8_t> sav;
  if (!readFile(p, sav)) {
    return false;
  }
  std::vector<SavBank> banks;
  if (!parseSav(sav.data(), sav.size(), hwType, crc, banks)) {
    PlatformManager::getInstance().log(LOG_INFO, TAG, "%s does not fit, ignored",
                                       p.c_str());
    return false;
  }
  for (const SavBank &b : banks) {
    c.applyFlashBank(b.chip, b.bank, b.data);
  }
  PlatformManager::getInstance().log(LOG_INFO, TAG, "%s: %d banks", p.c_str(),
                                     (int)banks.size());
  return true;
}
bool loadCartUnchecked(const std::string &file, LoadedCart &out,
                       std::string &err) {
  std::vector<uint8_t> crt;
  if (!readFile(path(file + ".crt"), crt)) {
    err = "cannot read the file (or > 1 MB)";
    return false;
  }
  CrtImage img;
  if (!parseCrt(crt.data(), crt.size(), img, err)) {
    return false;
  }
  out.cart = createCartridge(img, err);
  if (!out.cart) {
    return false;
  }
  out.hwType = img.hwType;
  out.crtCrc = crc32(crt.data(), crt.size());
  if (!applySav(path(file + ".sav"), *out.cart, out.hwType, out.crtCrc)) {
    applySav(path(file + ".sav.tmp"), *out.cart, out.hwType, out.crtCrc);
  }
  return true;
}
} // namespace

bool loadCart(const std::string &file, LoadedCart &out, std::string &err) {
  try {
    return loadCartUnchecked(file, out, err);
  } catch (const std::bad_alloc &) {
    out.cart.reset();
    err = "not enough memory";
    return false;
  }
}

bool loadTape(const std::string &file, T64Prg &out, std::string &err) {
  try {
    std::vector<uint8_t> t64;
    if (!readFile(path(file + ".t64"), t64)) {
      err = "cannot read the file (or > 1 MB)";
      return false;
    }
    return parseT64(t64.data(), t64.size(), out, err);
  } catch (const std::bad_alloc &) {
    err = "not enough memory";
    return false;
  }
}

bool writeSavFile(const std::string &file, const std::vector<uint8_t> &data) {
  std::string sav = path(file + ".sav");
  std::string tmp = sav + ".tmp";
  Lock l;
  File f = SD.open(tmp.c_str(), FILE_WRITE);
  if (!f) {
    return false;
  }
  size_t n = f.write(data.data(), data.size());
  f.close();
  if (n != data.size()) {
    SD.remove(tmp.c_str());
    return false;
  }
  SD.remove(sav.c_str());
  bool ok = SD.rename(tmp.c_str(), sav.c_str());
  PlatformManager::getInstance().log(LOG_INFO, TAG, "save %s: %s", sav.c_str(),
                                     ok ? "ok" : "failed");
  return ok;
}
#endif
