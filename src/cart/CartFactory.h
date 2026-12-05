// t-64: builds the cartridge object for a parsed .crt image (GPL-3.0)
#pragma once
#include "Cartridge.h"
#include "CrtFile.h"
#include <memory>
#include <string>

// nullptr and a message in err for unsupported types
std::unique_ptr<Cartridge> createCartridge(const CrtImage &img, std::string &err);
