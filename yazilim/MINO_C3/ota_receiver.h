#pragma once
#include "ota_policy.h"
#include "ota_trust.h"
#if defined(ARDUINO_ARCH_ESP32) && MINO_ENABLE_BLE
#include <esp_ota_ops.h>
#include <esp_partition.h>
#include <mbedtls/md.h>
#include <mbedtls/pk.h>
#include <mbedtls/sha256.h>
// All flash writes run on the main robot loop, never in the Bluetooth callback.
class OtaReceiver {
  using Meta=MinoOTA::Meta;
  const esp_partition_t* target=nullptr; esp_ota_handle_t handle=0;
  mbedtls_sha256_context sha{}; bool writing=false,shaLive=false,markerReady=false;
  Meta meta;uint32_t offset=0,stamp=0;char phase='I';const char* error="-";
  bool trusted() const {return sizeof(MINO_OTA_PUBLIC_KEY)>1;}
  bool signature(const Meta& m){
    char payload[150];m.canonical(payload,sizeof(payload));unsigned char hash[32];
    if(mbedtls_sha256(reinterpret_cast<const unsigned char*>(payload),strlen(payload),hash,0)!=0)return false;
    mbedtls_pk_context key;mbedtls_pk_init(&key);
    const char* pem=MINO_OTA_PUBLIC_KEY;
    const int parsed=mbedtls_pk_parse_public_key(&key,reinterpret_cast<const unsigned char*>(pem),strlen(pem)+1);
    const bool ok=parsed==0&&mbedtls_pk_can_do(&key,MBEDTLS_PK_ECDSA)&&mbedtls_pk_verify(&key,MBEDTLS_MD_SHA256,hash,sizeof(hash),m.sig,m.sigLen)==0;
    mbedtls_pk_free(&key);return ok;
  }
  void clearWrite(){if(writing){esp_ota_abort(handle);writing=false;}if(shaLive){mbedtls_sha256_free(&sha);shaLive=false;}}
  void fail(const char* why){clearWrite();phase='E';error=why;}
 public:
  uint32_t capacity() const {
    const auto* p=esp_ota_get_next_update_partition(nullptr);const auto* r=esp_ota_get_running_partition();
    // Only a real, distinct OTA slot may be erased. A huge_app initial layout is unsupported.
    return trusted()&&p&&r&&p->address!=r->address&&p->subtype>=ESP_PARTITION_SUBTYPE_APP_OTA_0&&p->subtype<=ESP_PARTITION_SUBTYPE_APP_OTA_15?p->size:0;
  }
  bool busy()const{return phase=='A'||phase=='R'||phase=='V'||phase=='C';}
  bool waiting()const{return phase=='A';}
  bool installing()const{return phase=='V'||phase=='C';}
  bool committed()const{return phase=='C';}
  uint32_t version()const{return meta.version;}
  bool declined()const{return phase=='D';}
  void decline(){if(phase=='A'){clearWrite();phase='D';error="declined";}}
  uint8_t percent()const{return meta.size?uint8_t(offset*100u/meta.size):0;}
  void status(char* out,size_t n,bool authSaved)const{
    snprintf(out,n,"M1|%lu|%08lx|%lu|%c|%lu|%s",(unsigned long)MINO_FW_CODE,(unsigned long)MinoOTA::profile(),(unsigned long)(authSaved?capacity():0),phase,(unsigned long)offset,error);
  }
  void disconnected(){if(phase=='A'||phase=='R'||phase=='V')fail("link");}
  // A durable, read-back verified boot intent must precede boot partition selection.
  void prepareCommit(bool saved){
    if(phase!='V')return;
    if(!saved){fail("marker");return;}
    markerReady=true;
  }
  void tick(uint32_t now){
    if((phase=='A'&&now-stamp>45000u)||(phase=='R'&&now-stamp>20000u))fail("timeout");
    if(phase=='V'&&!markerReady&&now-stamp>20000u)fail("marker");
    if(phase=='V'&&markerReady&&now-stamp>=650u){
      const auto rc=esp_ota_end(handle);writing=false;
      if(rc!=ESP_OK||esp_ota_set_boot_partition(target)!=ESP_OK){fail("image");return;}
      phase='C';stamp=now;
    }
    if(phase=='C'&&now-stamp>1800u)ESP.restart();
  }
  void approve(uint32_t now,bool saved){
    if(phase!='A')return;
    if(!saved){fail("save");return;}
    target=esp_ota_get_next_update_partition(nullptr);
    if(!target||!capacity()||meta.size>target->size){fail("partition");return;}
    if(esp_ota_begin(target,OTA_WITH_SEQUENTIAL_WRITES,&handle)!=ESP_OK){fail("begin");return;}
    writing=true;mbedtls_sha256_init(&sha);shaLive=true;
    if(mbedtls_sha256_starts(&sha,0)!=0){fail("sha");return;}
    phase='R';stamp=now;
  }
  void packet(const uint8_t* b,size_t n,uint32_t now,bool authSaved){
    if(!n||phase=='C'||phase=='D')return;
    if(b[0]==5&&n==1){decline();return;}
    if(b[0]==6&&n==1)return; // authenticated app approval is handled by the main loop after NVS save
    if(b[0]==4&&n==1){if(busy())fail("cancel");return;}
    if(b[0]==1){
      if(busy())return;
      offset=0;error="-";markerReady=false;Meta m;
      if(!authSaved||!m.parse(b,n,MINO_FW_CODE,MinoOTA::profile(),capacity())||!signature(m)){fail("meta");return;}
      meta=m;phase='A';stamp=now;return;
    }
    if(phase!='R')return;
    if(b[0]==2){
      if(!MinoOTA::chunk(b,n,offset,meta.size)){fail("offset");return;}
      if(esp_ota_write(handle,b+5,n-5)!=ESP_OK||mbedtls_sha256_update(&sha,b+5,n-5)!=0){fail("write");return;}
      offset+=n-5;stamp=now;return;
    }
    if(b[0]==3&&n==1){
      uint8_t h[32];
      if(offset!=meta.size||mbedtls_sha256_finish(&sha,h)!=0||memcmp(h,meta.hash,32)){fail("digest");return;}
      mbedtls_sha256_free(&sha);shaLive=false;phase='V';stamp=now;return;
    }
    fail("command");
  }
};
#endif
