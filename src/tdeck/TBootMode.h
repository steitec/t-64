// t-64: detect whether this firmware runs as a T-Boot slot (GPL-3.0)
#ifndef TBOOTMODE_H
#define TBOOTMODE_H
#ifdef BOARD_T_DECK
#include <esp_ota_ops.h>

// true if the running app partition is ota_0/ota_1, i.e. installed and started
// by the T-Boot launcher; a standalone install runs from the factory partition.
static inline bool tdeckUnderTBoot() {
  const esp_partition_t *run = esp_ota_get_running_partition();
  return run && (run->subtype == ESP_PARTITION_SUBTYPE_APP_OTA_0 ||
                 run->subtype == ESP_PARTITION_SUBTYPE_APP_OTA_1);
}
#endif
#endif // TBOOTMODE_H
