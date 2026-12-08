// t-64: game list for the /c64/ folder (GPL-3.0)
#ifndef TDECK_D64LIST_H
#define TDECK_D64LIST_H
#include <cstddef>
#include <string>
#include <vector>

struct D64Entry {
  std::string file;    // name without ".d64"/".crt"/".t64", as ExtCmd::ATTACHD64 expects
  std::string display; // for the list: '_' -> ' ', at most 38 characters
  bool cart = false;   // .crt cartridge instead of a .d64 disk
  bool tape = false;   // .t64 tape image (its first program is started)
};

// file name on the card: file + ".crt", ".t64" or ".d64"
std::string gameFileName(const D64Entry &e);

// keeps loadable *.d64, *.crt and *.t64 (case-insensitive), skips dot files,
// sorts case-insensitive (same name: .d64, .crt, .t64); cartridges end in
// " [crt]", tapes in " [t64]";
// returns at most maxEntries entries
std::vector<D64Entry> buildD64List(const std::vector<std::string> &names,
                                   size_t maxEntries = 512);

// fits into the parameter buffer of ExtCmd::ATTACHD64 (name + ".d64" + '\0')
bool d64NameLoadable(const std::string &file);

#endif // TDECK_D64LIST_H
