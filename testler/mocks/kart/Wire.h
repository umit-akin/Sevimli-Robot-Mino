#pragma once
#include "Arduino.h"
struct TwoWire{void begin(int,int){}void setClock(uint32_t){}void beginTransmission(uint8_t){}int endTransmission(){return board.oledFail?4:0;}};
inline TwoWire Wire;