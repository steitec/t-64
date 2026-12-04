// t-64: game list for the /c64/ folder (GPL-3.0)
#include "D64List.h"
#include <algorithm>
#include <cctype>

namespace {
constexpr size_t DISPLAY_MAX = 38;
constexpr size_t FILE_MAX = 240; // ExternalCmd::param[255], name starts at [2]

std::string lower(std::string s) {
  for (char &c : s) {
    c = (char)std::tolower((unsigned char)c);
  }
  return s;
}

std::string displayName(const std::string &file) {
  std::string d = file;
  std::replace(d.begin(), d.end(), '_', ' ');
  if (d.size() > DISPLAY_MAX) {
    d = d.substr(0, DISPLAY_MAX - 1) + ">"; // C64 font has no "~"
  }
  return d;
}
} // namespace

std::vector<D64Entry> buildD64List(const std::vector<std::string> &names,
                                   size_t maxEntries) {
  std::vector<D64Entry> out;
  for (const std::string &n : names) {
    if (n.size() <= 4 || n[0] == '.') {
      continue;
    }
    if (lower(n.substr(n.size() - 4)) != ".d64") {
      continue;
    }
    std::string file = n.substr(0, n.size() - 4);
    if (!d64NameLoadable(file)) {
      continue; // ExtCmd/attach could not take this name
    }
    out.push_back({file, displayName(file)});
  }
  std::sort(out.begin(), out.end(), [](const D64Entry &a, const D64Entry &b) {
    return lower(a.file) < lower(b.file);
  });
  if (out.size() > maxEntries) {
    out.resize(maxEntries);
  }
  return out;
}

bool d64NameLoadable(const std::string &file) {
  return !file.empty() && file.size() <= FILE_MAX &&
         file.find('\0') == std::string::npos;
}
