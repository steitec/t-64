/*
 Copyright (C) 2026 t-64 contributors, based on T-HMI-C64 by retroelec

 This program is free software; you can redistribute it and/or modify it
 under the terms of the GNU General Public License as published by the
 Free Software Foundation; either version 3 of the License, or (at your
 option) any later version.

 This program is distributed in the hope that it will be useful, but
 WITHOUT ANY WARRANTY; without even the implied warranty of MERCHANTABILITY
 or FITNESS FOR A PARTICULAR PURPOSE. See the GNU General Public License
 for more details.

 For the complete text of the GNU General Public License see
 http://www.gnu.org/licenses/.
*/
#include "../Config.h"
#ifdef USE_SDCARDSPI
#include "../platform/PlatformManager.h"
#include "SDCardSPI.h"
#include <SD.h>
#include <SPI.h>

extern SPIClass LCDspi; // display/st7789vserial/Display_ST7789.cpp

static const char *TAG = "SDCardSPI";

namespace {
class BusLock {
  Platform &p;
  bool locked;

public:
  explicit BusLock(Platform &pl) : p(pl), locked(pl.lock(portMAX_DELAY)) {}
  ~BusLock() {
    if (locked) {
      p.unlock();
    }
  }
  BusLock(const BusLock &) = delete;
  BusLock &operator=(const BusLock &) = delete;
};

File listdir;

std::string gamesDir() {
  std::string d = std::string("/") + Config::PATH;
  if (d.size() > 1 && d.back() == '/') {
    d.pop_back();
  }
  return d;
}
} // namespace

bool SDCardSPI::initialized = false;

bool SDCardSPI::init() {
  if (SDCardSPI::initialized) {
    return true;
  }
  BusLock lock(PlatformManager::getInstance());
  // LCDspi was started by the display driver (same pins)
  if (!SD.begin(Config::SD_CS_PIN, LCDspi, Config::SD_SPI_FREQ)) {
    PlatformManager::getInstance().log(LOG_ERROR, TAG, "SD card mount failed");
    return false;
  }
  File dir = SD.open(gamesDir().c_str());
  int cnt = 0;
  if (dir && dir.isDirectory()) {
    for (File e = dir.openNextFile(); e; e = dir.openNextFile()) {
      cnt++;
      e.close();
    }
  }
  PlatformManager::getInstance().log(
      LOG_INFO, TAG, "SD card mounted, %s: %s, %d entries", gamesDir().c_str(),
      (dir && dir.isDirectory()) ? "found" : "missing", cnt);
  if (dir) {
    dir.close();
  }
  SDCardSPI::initialized = true;
  return true;
}

bool SDCardSPI::open(const std::string &path, const char *mode) {
  if (!SDCardSPI::initialized) {
    return false;
  }
  BusLock lock(PlatformManager::getInstance());
  close();
  const char *m = FILE_READ;
  if (mode[0] == 'w') {
    m = FILE_WRITE;
  } else if (mode[0] == 'a') {
    m = FILE_APPEND;
  } else if (std::string(mode).find('+') != std::string::npos) {
    m = "r+";
  }
  std::string path1 = (path[0] == '/') ? path : '/' + path;
  file = SD.open(path1.c_str(), m);
  return file;
}

size_t SDCardSPI::read(void *buffer, size_t count) {
  BusLock lock(PlatformManager::getInstance());
  return file ? file.read((uint8_t *)buffer, count) : 0;
}

size_t SDCardSPI::write(const void *buffer, size_t count) {
  BusLock lock(PlatformManager::getInstance());
  return file ? file.write((const uint8_t *)buffer, count) : 0;
}

bool SDCardSPI::seek(long offset, int origin) {
  if (!file) {
    return false;
  }
  BusLock lock(PlatformManager::getInstance());
  if (origin == SEEK_SET) {
    return file.seek(offset);
  }
  if (origin == SEEK_CUR) {
    return file.seek(file.position() + offset);
  }
  if (origin == SEEK_END) {
    return file.seek(file.size() + offset);
  }
  return false;
}

long SDCardSPI::tell() const { return file ? file.position() : -1; }

bool SDCardSPI::eof() { return file && (!file.available()); }

int64_t SDCardSPI::size() {
  return file ? static_cast<int64_t>(file.size()) : -1;
}

void SDCardSPI::close() {
  if (file) {
    file.close();
  }
}

bool SDCardSPI::listnextentry(std::string &name, bool start) {
  name = "";
  if (!SDCardSPI::initialized) {
    return false;
  }
  BusLock lock(PlatformManager::getInstance());
  if (start) {
    if (listdir) {
      listdir.close();
    }
    listdir = SD.open(gamesDir().c_str());
    if (!listdir || !listdir.isDirectory()) {
      PlatformManager::getInstance().log(LOG_INFO, TAG, "cannot open %s",
                                         gamesDir().c_str());
      return false;
    }
  }
  if (!listdir) {
    return false;
  }
  File entry = listdir.openNextFile();
  if (!entry) {
    listdir.close();
    return true;
  }
  if (!entry.isDirectory()) {
    name = entry.name();
  } else {
    name = " "; // skip directories but keep iterating (empty = end of list)
  }
  entry.close();
  return true;
}

SDCardSPI::~SDCardSPI() { close(); }

#endif
