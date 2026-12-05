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

constexpr const char *CART_MARK = " [crt]";

std::string displayName(const std::string &file, bool cart) {
  std::string d = file;
  std::replace(d.begin(), d.end(), '_', ' ');
  const size_t max = cart ? DISPLAY_MAX - strlen(CART_MARK) : DISPLAY_MAX;
  if (d.size() > max) {
    d = d.substr(0, max - 1) + ">"; // C64 font has no "~"
  }
  return cart ? d + CART_MARK : d;
}
} // namespace

std::vector<D64Entry> buildD64List(const std::vector<std::string> &names,
                                   size_t maxEntries) {
  std::vector<D64Entry> out;
  for (const std::string &n : names) {
    if (n.size() <= 4 || n[0] == '.') {
      continue;
    }
    std::string ext = lower(n.substr(n.size() - 4));
    if (ext != ".d64" && ext != ".crt") {
      continue;
    }
    bool cart = ext == ".crt";
    std::string file = n.substr(0, n.size() - 4);
    if (!d64NameLoadable(file)) {
      continue; // ExtCmd/attach could not take this name
    }
    out.push_back({file, displayName(file, cart), cart});
  }
  std::sort(out.begin(), out.end(), [](const D64Entry &a, const D64Entry &b) {
    std::string la = lower(a.file), lb = lower(b.file);
    return la != lb ? la < lb : (!a.cart && b.cart);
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
  return e.file + (e.cart ? ".crt" : ".d64");
}
