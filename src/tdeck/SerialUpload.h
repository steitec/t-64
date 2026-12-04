// t-64: copy games to the SD card over the USB serial port (GPL-3.0)
// Protocol (host -> device lines, device answers start with "T64:"):
//   T64LS                         -> T64:F <size> <name> ... T64:END
//   T64PUT <size> <crc32hex> <name> -> T64:READY, then per 4096-byte chunk
//        the host waits for T64:ACK <bytes>; at the end T64:OK|T64:ERR <msg>
//   T64RM <name>                  -> T64:OK|T64:ERR <msg>
//   T64SHOT -> T64:SHOT <w> <h> <frame> <16 rgb565 hex>, 200x T64:D <hex>, T64:END
// Files live in the games folder (Config::PATH). Host tool: scripts/t64_upload.py
#ifndef TDECK_SERIALUPLOAD_H
#define TDECK_SERIALUPLOAD_H
#ifdef BOARD_T_DECK
#include <cstdint>
void startSerialUpload();
// what the display shows now (320x200 colour indices + border colour)
void setScreenshotSource(const uint8_t *bitmap, uint8_t frameColor);
#endif
#endif // TDECK_SERIALUPLOAD_H
