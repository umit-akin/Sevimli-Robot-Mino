// Existing MINO C3 wiring; SH1106(G) only, check module controller and 3.3V operation.
// Arduino Library Manager: Adafruit SH110X, Adafruit GFX, Adafruit BusIO.
#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SH110X.h>
Adafruit_SH1106G oled(128,64,&Wire,-1);
void setup() {
  Serial.begin(115200);
  Wire.begin(4,5);
  Wire.setClock(100000);
  uint8_t a=0;
  for (uint8_t x=0x3C;x<=0x3D;x++) {
    Wire.beginTransmission(x);
    if (Wire.endTransmission()==0) {a=x; break;}
  }
  if (!a || !oled.begin(a,false)) {Serial.println("OLED bulunamadi; adres/pin/kontrolcuyu kontrol edin.");return;}
  oled.clearDisplay();
  oled.drawRect(0,0,128,64,SH110X_WHITE);
  oled.fillRoundRect(26,15,26,30,10,SH110X_WHITE);
  oled.fillRoundRect(76,15,26,30,10,SH110X_WHITE);
  oled.drawLine(57,53,64,57,SH110X_WHITE); oled.drawLine(64,57,71,53,SH110X_WHITE);
  oled.display();
  Serial.printf("OLED adresi: 0x%02X\n",a);
}
void loop() {}
