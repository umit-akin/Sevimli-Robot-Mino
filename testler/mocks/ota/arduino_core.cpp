// Arduino-ESP32 3.x cekirdeginin acilis davranisinin taklidi (cores/esp32/esp32-hal-misc.c, initArduino):
// CONFIG_APP_ROLLBACK_ENABLE acikken, taslak verifyRollbackLater() ile true donmezse,
// PENDING_VERIFY imaj setup() calismadan "gecerli" isaretlenir. Zayif varsayilan: false.
#include "esp_ota_ops.h"
extern "C" __attribute__((weak)) bool verifyRollbackLater(){return false;}
void mockArduinoInit(){
  if(verifyRollbackLater())return;
  esp_ota_img_states_t s;
  if(esp_ota_get_state_partition(esp_ota_get_running_partition(),&s)==ESP_OK&&s==ESP_OTA_IMG_PENDING_VERIFY)
    esp_ota_mark_app_valid_cancel_rollback();
}
