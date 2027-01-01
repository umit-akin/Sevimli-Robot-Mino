#pragma once
#include <stdint.h>
#if defined(ARDUINO_ARCH_ESP32)
#include <esp_ota_ops.h>
#endif
// New firmware must pass a bounded, continuously healthy probation before
// responding to peers or moving. Only the ESP bootloader may choose a rollback
// image; no application-managed downgrade or signature bypass exists.
#if defined(ARDUINO_ARCH_ESP32)
// Arduino-ESP32 (CONFIG_APP_ROLLBACK_ENABLE=y) marks a PENDING_VERIFY image as
// valid in initArduino(), before setup(), unless this weak C hook returns true.
// Without it pending() is never true, the bootloader can never roll back and
// confirm()/rollback() below do nothing. This header is included only by app.cpp.
extern "C" bool verifyRollbackLater(){return true;}
#endif
namespace MinoBoot {
enum Result { NORMAL, CHECKING, READY, FAILED };
class Trial {
  Result state=NORMAL;
  uint32_t since=0,healthySince=0;
  bool stable=false;
public:
  static constexpr uint32_t STABLE_MS=2000, DEADLINE_MS=8000;
  void begin(bool required,uint32_t now){
    state=required?CHECKING:NORMAL;since=now;stable=false;healthySince=now;
  }
  Result result()const{return state;}
  Result tick(uint32_t now,bool healthy){
    if(state!=CHECKING)return state;
    if(now-since>=DEADLINE_MS){state=FAILED;return state;}
    if(!healthy){stable=false;return state;}
    if(!stable){stable=true;healthySince=now;}
    if(now-healthySince>=STABLE_MS)state=READY;
    return state;
  }
};
inline bool pending(){
#if defined(ARDUINO_ARCH_ESP32)
  esp_ota_img_states_t state;
  const auto* part=esp_ota_get_running_partition();
  return part&&esp_ota_get_state_partition(part,&state)==ESP_OK&&state==ESP_OTA_IMG_PENDING_VERIFY;
#else
  return false;
#endif
}
inline bool confirm(bool wasPending){
#if defined(ARDUINO_ARCH_ESP32)
  if(wasPending)return pending()&&esp_ota_mark_app_valid_cancel_rollback()==ESP_OK;
#else
  (void)wasPending;
#endif
  return true;
}
inline bool rollback(){
#if defined(ARDUINO_ARCH_ESP32)
  // Unavailable on factory-only layouts or bootloaders without rollback.
  if(pending()&&esp_ota_check_rollback_is_possible())
    return esp_ota_mark_app_invalid_rollback_and_reboot()==ESP_OK;
#endif
  return false;
}
}
