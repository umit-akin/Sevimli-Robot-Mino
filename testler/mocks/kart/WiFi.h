#pragma once
// ESP32 WiFi taklidi: ag hemen kurulur, adres sabittir.
#include "Arduino.h"
enum{WIFI_OFF,WIFI_STA,WIFI_AP};enum{WL_CONNECTED=3,WL_DISCONNECTED=6};
#define WIFI_POWER_8_5dBm 34
struct IPAddress{const char* s;String toString()const{return s;}operator const char*()const{return s;}};
struct WiFiMock{
  bool sta=false;void persistent(bool){}void mode(int){}
  bool softAP(const char*,const char*,int,int,int){return true;}void softAPdisconnect(bool){}
  void setTxPower(int){}void setAutoReconnect(bool){}IPAddress softAPIP(){return {"192.168.4.1"};}IPAddress localIP(){return {"192.168.1.50"};}
  void begin(const char*,const char*){sta=true;}void disconnect(bool,bool){sta=false;}int status(){return sta?WL_CONNECTED:WL_DISCONNECTED;}
};
inline WiFiMock WiFi;
