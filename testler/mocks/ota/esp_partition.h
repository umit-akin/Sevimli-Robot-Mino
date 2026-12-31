#pragma once
#include <stdint.h>
struct esp_partition_t {uint32_t address,size,subtype;};
constexpr uint32_t ESP_PARTITION_SUBTYPE_APP_OTA_0=0x10,ESP_PARTITION_SUBTYPE_APP_OTA_15=0x1f;
