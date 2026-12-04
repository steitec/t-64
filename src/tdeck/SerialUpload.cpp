// t-64: copy games to the SD card over the USB serial port (GPL-3.0)
#include "../Config.h"
#ifdef BOARD_T_DECK
#include "SerialUpload.h"
#include "../display/DisplayDriver.h"
#include "../platform/PlatformManager.h"
#include <atomic>
#include <Arduino.h>
#include <SD.h>
#include <cstring>
#include <string>

namespace {
constexpr uint32_t DATA_TIMEOUT_MS = 5000;
constexpr size_t CHUNK = 4096;

uint32_t crc32Update(uint32_t crc, const uint8_t *p, size_t n) {
  crc = ~crc;
  while (n--) {
    crc ^= *p++;
    for (int k = 0; k < 8; k++) {
      crc = (crc >> 1) ^ (0xEDB88320u & (0u - (crc & 1u)));
    }
  }
  return ~crc;
}

std::string dirPath() {
  std::string d = std::string("/") + Config::PATH;
  if (d.size() > 1 && d.back() == '/') {
    d.pop_back();
  }
  return d;
}

bool validName(const std::string &n) {
  return !n.empty() && n.size() <= 200 && n.find('/') == std::string::npos &&
         n.find('\\') == std::string::npos && n != "." && n != "..";
}

void reply(const char *fmt, ...) {
  char buf[300];
  va_list a;
  va_start(a, fmt);
  vsnprintf(buf, sizeof(buf), fmt, a);
  va_end(a);
  Serial.print("T64:");
  Serial.print(buf);
  Serial.print("\n");
  Serial.flush();
}

struct Lock {
  Lock() { PlatformManager::getInstance().lock(portMAX_DELAY); }
  ~Lock() { PlatformManager::getInstance().unlock(); }
};

void cmdList() {
  {
    Lock l;
    File dir = SD.open(dirPath().c_str());
    if (dir && dir.isDirectory()) {
      for (File e = dir.openNextFile(); e; e = dir.openNextFile()) {
        if (!e.isDirectory()) {
          reply("F %u %s", (unsigned)e.size(), e.name());
        }
        e.close();
      }
    }
    if (dir) {
      dir.close();
    }
  }
  reply("END");
}

void cmdRemove(const std::string &name) {
  if (!validName(name)) {
    reply("ERR bad name");
    return;
  }
  bool ok;
  {
    Lock l;
    ok = SD.remove((dirPath() + "/" + name).c_str());
  }
  reply(ok ? "OK" : "ERR remove failed");
}

void cmdPut(uint32_t size, uint32_t crcExpected, const std::string &name) {
  if (!validName(name)) {
    reply("ERR bad name");
    return;
  }
  std::string path = dirPath() + "/" + name;
  std::string tmp = dirPath() + "/.upload.tmp";
  File f;
  {
    Lock l;
    if (!SD.exists(dirPath().c_str())) {
      SD.mkdir(dirPath().c_str());
    }
    f = SD.open(tmp.c_str(), FILE_WRITE);
  }
  if (!f) {
    reply("ERR cannot create file (SD card?)");
    return;
  }
  reply("READY");
  static uint8_t buf[CHUNK];
  uint32_t got = 0, crc = 0, last = millis();
  bool ok = true;
  while (got < size) {
    size_t want = std::min<size_t>(CHUNK, size - got);
    size_t n = Serial.readBytes(buf, want);
    if (n == 0) {
      if (millis() - last > DATA_TIMEOUT_MS) {
        ok = false;
        break;
      }
      continue;
    }
    last = millis();
    crc = crc32Update(crc, buf, n);
    {
      Lock l;
      if (f.write(buf, n) != n) {
        ok = false;
      }
    }
    if (!ok) {
      break;
    }
    got += n;
    if (got % CHUNK == 0 && got < size) {
      reply("ACK %u", (unsigned)got); // flow control: host sends next chunk
    }
  }
  {
    Lock l;
    f.close();
    if (ok && crc == crcExpected) {
      SD.remove(path.c_str());
      ok = SD.rename(tmp.c_str(), path.c_str());
    } else {
      SD.remove(tmp.c_str());
    }
  }
  if (got < size) {
    reply("ERR timeout after %u of %u bytes", (unsigned)got, (unsigned)size);
  } else if (crc != crcExpected) {
    reply("ERR checksum mismatch");
  } else {
    reply(ok ? "OK" : "ERR write failed");
  }
}

std::atomic<const uint8_t *> shotBitmap{nullptr};
std::atomic<uint8_t> shotFrame{0};

void cmdShot() {
  const uint8_t *bm = shotBitmap.load();
  if (!bm) {
    reply("ERR no picture yet");
    return;
  }
  char line[8 + 2 * 320 + 2];
  int n = snprintf(line, sizeof(line), "SHOT 320 200 %u", shotFrame.load());
  for (int i = 0; i < 16; i++) {
    n += snprintf(line + n, sizeof(line) - n, " %04x",
                  DisplayDriver::paletteColor(i));
  }
  reply("%s", line);
  static const char hex[] = "0123456789abcdef";
  for (int y = 0; y < 200; y++) {
    // one write per line, so log output of other tasks cannot split it
    int p = 0;
    memcpy(line, "T64:D ", 6);
    p = 6;
    for (int x = 0; x < 320; x += 2) {
      // two pixels per byte (colour indices are 0..15)
      uint8_t v = (uint8_t)(((bm[y * 320 + x] & 15) << 4) |
                            (bm[y * 320 + x + 1] & 15));
      line[p++] = hex[v >> 4];
      line[p++] = hex[v & 15];
    }
    line[p++] = '\n';
    Serial.write((const uint8_t *)line, p);
  }
  Serial.flush();
  reply("END");
}

void uploadTask(void *) {
  Serial.setTimeout(200);
  std::string line;
  while (true) {
    int c = Serial.read();
    if (c < 0) {
      vTaskDelay(pdMS_TO_TICKS(20));
      continue;
    }
    if (c == '\r') {
      continue;
    }
    if (c != '\n') {
      if (line.size() < 300) {
        line.push_back((char)c);
      }
      continue;
    }
    if (line == "T64LS") {
      cmdList();
    } else if (line == "T64SHOT") {
      cmdShot();
    } else if (line.rfind("T64RM ", 0) == 0) {
      cmdRemove(line.substr(6));
    } else if (line.rfind("T64PUT ", 0) == 0) {
      unsigned size = 0, crc = 0;
      int pos = 0;
      if (sscanf(line.c_str() + 7, "%u %x %n", &size, &crc, &pos) == 2 &&
          pos > 0) {
        cmdPut(size, crc, line.substr(7 + pos));
      } else {
        reply("ERR bad PUT");
      }
    }
    line.clear();
  }
}
} // namespace

void setScreenshotSource(const uint8_t *bitmap, uint8_t frameColor) {
  shotBitmap.store(bitmap);
  shotFrame.store(frameColor & 15);
}

void startSerialUpload() {
  xTaskCreatePinnedToCore(uploadTask, "t64upload", 6144, nullptr, 1, nullptr,
                          0);
}
#endif
