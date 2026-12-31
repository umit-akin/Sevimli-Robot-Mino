#pragma once
#include "pairing.h"
#include <stdio.h>
#if defined(ARDUINO_ARCH_ESP32)
#include <mbedtls/md.h>
#elif defined(MINO_SECURITY_HOST_TEST)
#include <openssl/hmac.h>
#else
#error "Authentication crypto requires ESP32 mbedTLS or explicit host test OpenSSL"
#endif
namespace Pairing {
// Key is 256 random bits encoded as hex; both platforms use the same ASCII wire key.
inline bool proof(const char* key,const char* role,const char* id,const char* server,const char* client,char out[65]){
  char msg[112];int n=snprintf(msg,sizeof(msg),"MINO1|%s|%s|%s|%s",role,id,server,client);
  if(n<0||size_t(n)>=sizeof(msg)||!hex(key,64)||!hex(server,32)||!hex(client,32))return false;
  uint8_t mac[32];
#if defined(ARDUINO_ARCH_ESP32)
  if(mbedtls_md_hmac(mbedtls_md_info_from_type(MBEDTLS_MD_SHA256),reinterpret_cast<const unsigned char*>(key),64,reinterpret_cast<const unsigned char*>(msg),size_t(n),mac)!=0)return false;
#else
  unsigned int len=0;if(!HMAC(EVP_sha256(),key,64,reinterpret_cast<const unsigned char*>(msg),size_t(n),mac,&len)||len!=32)return false;
#endif
  encode(mac,32,out);return true;
}
}
