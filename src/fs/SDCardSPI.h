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
#ifndef SDCARDSPI_H
#define SDCARDSPI_H

#include "../Config.h"
#ifdef USE_SDCARDSPI
#include "FileDriver.h"
#include <FS.h>
#include <cstdint>

// SD card on an SPI bus shared with the display (T-Deck). Every access holds
// the platform lock, which C64Emu::loop() also holds while refreshing the LCD.
class SDCardSPI : public FileDriver {
private:
  static bool initialized;
  File file;

public:
  bool init() override;
  bool open(const std::string &path, const char *mode) override;
  size_t read(void *buffer, size_t count) override;
  size_t write(const void *buffer, size_t count) override;
  bool seek(long offset, int origin) override;
  long tell() const override;
  bool eof() override;
  int64_t size() override;
  void close() override;
  // lists the entries of Config::PATH (the games folder)
  bool listnextentry(std::string &name, bool start) override;
  ~SDCardSPI();
};

#endif
#endif // SDCARDSPI_H
