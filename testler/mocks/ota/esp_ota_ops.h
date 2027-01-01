#pragma once
#include "esp_partition.h"
#include <stddef.h>
#include <vector>
using esp_ota_handle_t=int;
constexpr int ESP_OK=0;constexpr size_t OTA_WITH_SEQUENTIAL_WRITES=0xfffffffe;
inline esp_partition_t mockCurrent{0x10000,0x1e0000,0x10},mockNext{0x1f0000,0x1e0000,0x11};
inline bool mockAvailable=true,mockSig=true,mockWrite=true,mockEnd=true,mockSet=true,mockActive=false;
inline int mockBegins=0,mockAborts=0,mockCommits=0,mockRestarts=0;inline std::vector<uint8_t> mockBytes;
inline const esp_partition_t* esp_ota_get_next_update_partition(const void*){return mockAvailable?&mockNext:nullptr;}
inline const esp_partition_t* esp_ota_get_running_partition(){return &mockCurrent;}
inline int esp_ota_begin(const esp_partition_t*,size_t,esp_ota_handle_t* h){*h=1;mockActive=true;++mockBegins;mockBytes.clear();return 0;}
inline int esp_ota_abort(esp_ota_handle_t){mockActive=false;++mockAborts;return 0;}
inline int esp_ota_write(esp_ota_handle_t,const void* d,size_t n){if(!mockWrite||!mockActive)return -1;auto p=static_cast<const uint8_t*>(d);mockBytes.insert(mockBytes.end(),p,p+n);return 0;}
inline int esp_ota_end(esp_ota_handle_t){mockActive=false;return mockEnd?0:-1;}
inline int esp_ota_set_boot_partition(const esp_partition_t*){if(!mockSet)return -1;mockCommits++;return 0;}
struct MockESP{void restart(){mockRestarts++;}};inline MockESP ESP;

enum esp_ota_img_states_t { ESP_OTA_IMG_NEW, ESP_OTA_IMG_PENDING_VERIFY, ESP_OTA_IMG_VALID, ESP_OTA_IMG_INVALID, ESP_OTA_IMG_ABORTED };
inline bool mockStateRead=true,mockRollbackAvailable=true,mockMarkValid=true,mockMarkInvalid=true;
inline int mockConfirmCalls=0,mockRollbackCalls=0;
inline esp_ota_img_states_t mockState=ESP_OTA_IMG_PENDING_VERIFY;
inline int esp_ota_get_state_partition(const esp_partition_t*,esp_ota_img_states_t* s){if(!mockStateRead)return -1;*s=mockState;return ESP_OK;}
inline int esp_ota_mark_app_valid_cancel_rollback(){mockConfirmCalls++;if(!mockMarkValid)return -1;mockState=ESP_OTA_IMG_VALID;return ESP_OK;}
inline bool esp_ota_check_rollback_is_possible(){return mockRollbackAvailable;}
inline int esp_ota_mark_app_invalid_rollback_and_reboot(){mockRollbackCalls++;if(!mockMarkInvalid)return -1;mockState=ESP_OTA_IMG_INVALID;mockRestarts++;return ESP_OK;}
// Arduino-ESP32 core init, emulated in arduino_core.cpp (weak hook defaults to false).
extern "C" bool verifyRollbackLater();
void mockArduinoInit();
