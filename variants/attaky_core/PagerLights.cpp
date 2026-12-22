#include "AttakyCoreBoard.h"

namespace {
constexpr uint8_t GPIO_EXP=0x59;
bool put(uint8_t addr, uint8_t reg, uint8_t value) {
  Wire.beginTransmission(addr);
  Wire.write(reg);
  Wire.write(value);
  return Wire.endTransmission()==0;
}
int readWord(uint8_t addr, uint8_t reg) {
  Wire.beginTransmission(addr);
  Wire.write(reg);
  if (Wire.endTransmission(false) || Wire.requestFrom((int)addr,2)!=2) return -1;
  int high=Wire.read();
  return (high<<8) | Wire.read();
}
// Only the main loop updates the P1 latch. Combine the two outputs on each write.
uint8_t rgbMask=0;
bool motor=false, retryOff=false;
uint32_t motorStart=0;
bool outputs(uint8_t mask, bool running) {
  Wire.beginTransmission(GPIO_EXP);
  Wire.write(3);
  if (Wire.endTransmission() || Wire.requestFrom((int)GPIO_EXP,1)!=1) return false;
  uint8_t keep=Wire.read() & 0xe8; // P13 touch reset and P15..17
  return put(GPIO_EXP,3,keep | (7^(mask&7)) | (running ? 0x10 : 0));
}
bool rgb(uint8_t mask) {
  if (!outputs(mask,motor)) return false;
  rgbMask=mask;
  return true;
}
uint8_t queue[12], head=0, count=0;
bool lit=false, gap=false;
uint32_t changed=0;
void flash(uint32_t now) {
  if (lit) {
    if (now-changed>=380 && rgb(0)) { lit=false; gap=true; changed=now; }
  } else if (count && (!gap || now-changed>=130) && rgb(queue[head])) {
    head=(head+1)%sizeof(queue);
    --count; lit=true; changed=now;
  }
}
}
bool AttakyCoreBoard::pulseMotor() {
  if (!motorReady() || retryOff || motor) return false;
  motorStart=millis();
  motor=outputs(rgbMask,true);
  retryOff=!motor;
  return motor;
}
void AttakyCoreBoard::stopMotor() {
  if (!motor && !retryOff) return;
  motor=false;
  retryOff=!outputs(rgbMask,false);
}
bool pagerRGB=true;
int pagerMin=0,pagerMax=0;
int pagerBattery() {
  int soc=readWord(0x36,4);
  if (soc<0 || soc>110*256) return -1;
  return min(100,(soc+128)/256);
}
void AttakyCoreBoard::alert(Alert color) {
  if (!pagerRGB) return;
  if (_buttons.isReady() && count<sizeof(queue)) queue[(head+count++)%sizeof(queue)]=color;
}
void AttakyCoreBoard::serviceLights(bool connected) {
  static bool wasConnected=false, low=false;
  static uint32_t battery=0;
  uint32_t now=millis();
  if (retryOff || (motor && now-motorStart>=250)) stopMotor();
  if (connected && !wasConnected) alert(Connected);
  wasConnected=connected;
  if (now-battery>=10000) {
    battery=now;
    int mv=getBattMilliVolts();
    if (mv>0) {
      if (!pagerMin || mv<pagerMin) pagerMin=mv;
      if (mv>pagerMax) pagerMax=mv;
    }
    int soc=readWord(0x36,4); // MAX17048 state of charge, unsigned 8.8 percent
    if (soc>=0 && soc<=15*256 && !low) { low=true; alert(Low); }
    if (soc>=20*256 && soc<=110*256) low=false;
  }
  if (!pagerRGB) { count=0; if (lit && rgb(0)) lit=false; }
  else flash(now);

}
