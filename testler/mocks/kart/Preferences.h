#pragma once
#include "Arduino.h"
// Flas taklidi: ayni sureçte yeniden acilinca veriler durur.
class Preferences {
  std::string ns;
 public:
  bool begin(const char* n,bool=false){ns=std::string(n)+"/";return !board.flashOpenFail;}
  void end(){}
  bool isKey(const char* k){return board.flash.count(ns+k)!=0;}
  size_t getBytesLength(const char* k){auto i=board.flash.find(ns+k);return i==board.flash.end()?0:i->second.size();}
  size_t getBytes(const char* k,void* d,size_t n){auto i=board.flash.find(ns+k);if(i==board.flash.end()||i->second.size()>n)return 0;memcpy(d,i->second.data(),i->second.size());return i->second.size();}
  size_t putBytes(const char* k,const void* d,size_t n){if(board.flashFailNext||ns+k==board.flashFailKey){board.flashFailNext=false;return 0;}if(board.flashTornNext||ns+k==board.flashTornKey){board.flashTornNext=false;board.flash[ns+k]=std::string(static_cast<const char*>(d),n/2);return n/2;}board.flash[ns+k]=std::string(static_cast<const char*>(d),n);board.flashWrites++;return n;}
  bool clear(){for(auto i=board.flash.begin();i!=board.flash.end();)if(!i->first.compare(0,ns.size(),ns))i=board.flash.erase(i);else ++i;return true;}
  bool remove(const char* k){return board.flash.erase(ns+k)>0;}
};