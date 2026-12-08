// t-64: game list for the /c64/ folder (GPL-3.0)
#include "D64List.h"
#include <algorithm>
#include <cctype>
#include <cstring>

namespace {
constexpr size_t DISPLAY_MAX = 38;
constexpr size_t FILE_MAX = 240; // ExternalCmd::param[255], name starts at [2]

std::string lower(std::string s) {
  for (char &c : s) {
    c = (char)std::tolower((unsigned char)c);
  }
  return s;
}

// mark: "" for disks, " [crt]" or " [t64]"
std::string displayName(const std::string &file, const char *mark) {
  std::string d = file;
  std::replace(d.begin(), d.end(), '_', ' ');
  const size_t max = DISPLAY_MAX - strlen(mark);
  if (d.size() > max) {
    d = d.substr(0, max - 1) + ">"; // C64 font has no "~"
  }
  return d + mark;
}

int kindRank(const D64Entry &e) { return e.cart ? 1 : e.tape ? 2 : 0; }
} // namespace

std::vector<D64Entry> buildD64List(const std::vector<std::string> &names,
                                   size_t maxEntries) {
  std::vector<D64Entry> out;
  for (const std::string &n : names) {
    if (n.size() <= 4 || n[0] == '.') {
      continue;
    }
    std::string ext = lower(n.substr(n.size() - 4));
    if (ext != ".d64" && ext != ".crt" && ext != ".t64") {
      continue;
    }
    bool cart = ext == ".crt", tape = ext == ".t64";
    std::string file = n.substr(0, n.size() - 4);
    if (!d64NameLoadable(file)) {
      continue; // ExtCmd/attach could not take this name
    }
    out.push_back({file, displayName(file, cart ? " [crt]" : tape ? " [t64]" : ""),
                   cart, tape});
  }
  std::sort(out.begin(), out.end(), [](const D64Entry &a, const D64Entry &b) {
    std::string la = lower(a.file), lb = lower(b.file);
    return la != lb ? la < lb : kindRank(a) < kindRank(b);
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

std::string gameFileName(const D64Entry &e) {
  return e.file + (e.cart ? ".crt" : e.tape ? ".t64" : ".d64");
}
