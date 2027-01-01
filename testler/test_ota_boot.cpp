#define ARDUINO_ARCH_ESP32 1
#include "../yazilim/MINO_C3/ota_boot.h"
#include <cassert>
#include <cstdio>
using namespace MinoBoot;
int main(){
  // Cekirdek acilisi yeni imaji kendiliginden onaylamamali; yoksa geri donus hic mumkun olmaz.
  mockArduinoInit();assert(pending()&&mockState==ESP_OTA_IMG_PENDING_VERIFY&&!mockConfirmCalls);
  Trial t;t.begin(false,0);assert(t.tick(9000,false)==NORMAL);
  t.begin(true,0);assert(t.tick(0,true)==CHECKING);assert(t.tick(1999,true)==CHECKING);assert(t.tick(2000,true)==READY);
  t.begin(true,100);assert(t.tick(100,true)==CHECKING);assert(t.tick(1800,false)==CHECKING);assert(t.tick(2000,true)==CHECKING);assert(t.tick(3999,true)==CHECKING);assert(t.tick(4000,true)==READY);
  t.begin(true,100);assert(t.tick(8099,false)==CHECKING);assert(t.tick(8100,true)==FAILED);assert(t.tick(10000,true)==FAILED);
  t.begin(true,0xfffffff0u);assert(t.tick(0xfffffff0u,true)==CHECKING);assert(t.tick(1984,true)==READY);
  mockStateRead=false;assert(!pending());assert(confirm(false));assert(!mockConfirmCalls&&!rollback()&&!mockRollbackCalls);
  mockStateRead=true;mockState=ESP_OTA_IMG_VALID;assert(!pending());assert(!rollback());assert(!confirm(true));
  mockState=ESP_OTA_IMG_PENDING_VERIFY;assert(pending());mockMarkValid=false;assert(!confirm(true));assert(pending());
  mockMarkValid=true;assert(confirm(true));assert(!pending()&&mockConfirmCalls==2);
  mockState=ESP_OTA_IMG_PENDING_VERIFY;mockRollbackAvailable=false;assert(!rollback()&&!mockRollbackCalls&&!mockRestarts);
  mockRollbackAvailable=true;mockMarkInvalid=false;assert(!rollback()&&mockRollbackCalls==1&&!mockRestarts);
  mockMarkInvalid=true;assert(rollback()&&mockRollbackCalls==2&&mockRestarts==1);
  assert(!rollback()&&mockRollbackCalls==2); // cannot repeat rollback on invalid image
  puts("GECTI OTA acilis: cekirdek onayi ertelendi, kesintisiz saglik, zaman asimi/tasma, onay hatasi, destekli bootloader geri donusu ve destek yokken guvenli durus (mock)");
}
