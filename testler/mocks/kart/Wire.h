#pragma once
#include "Arduino.h"
struct TwoWire{void begin(int,int){}void setClock(uint32_t){}void beginTransmission(uint8_t){}int endTransmission(){return 0;}};
inline TwoWire Wire;