// Optional peripherals fail independently. All bus transactions run on the UI loop.
bool pagerImuOK=false;
static bool motionEnabled=false;
static bool fetchPager(uint8_t addr,uint8_t reg,uint8_t *data,int len) {
  // Some revisions repeat the first byte after a reset. Address IMU bytes explicitly.
  if (addr==0x6b && len>1) {
    for (int i=0;i<len;i++) if (!fetchPager(addr,reg+i,data+i,1)) return false;
    return true;
  }
  Wire.beginTransmission(addr);
  Wire.write(reg);
  if (Wire.endTransmission(false) || Wire.requestFrom(int(addr),len)!=len) return false;
  for (int i=0;i<len;i++) data[i]=Wire.read();
  return true;
}
static void pagerSafe(DisplayDriver* d,const char* why) {
  Serial.printf("PAGER SAFE MODE %s\n",why);
  if (d) {
    d->startFrame();
    d->setTextSize(1);
    d->drawTextCentered(64,6,"SAFE MODE");
    d->drawTextCentered(64,19,why);
    d->drawTextCentered(64,33,"Mesh offline");
    d->drawTextCentered(64,47,"Release BOOT to retry");
    d->endFrame();
  }
  // Cold boot or a deliberate press and release retries, never auto-format.
  while (digitalRead(38)) delay(40);
  while (!digitalRead(38)) delay(40);
  delay(300);
  ESP.restart();
}
static void pagerProbe() {
  uint8_t id=0;
  if (millis()<400) delay(400-millis());
  pagerImuOK=fetchPager(0x6b,0,&id,1) && id==5;
  Serial.printf("Pager 1.19.0-A010 Classic radio=TCXO touch=off imu=%d\n",pagerImuOK);
}
bool pagerMotion(bool on) {
  if (!pagerImuOK) return false;
  auto wr=[](uint8_t reg,uint8_t val){
    Wire.beginTransmission(0x6b);
    Wire.write(reg); Wire.write(val);
    return Wire.endTransmission()==0;
  };
  motionEnabled=false;
  if (!on) return wr(8,0) && wr(2,0x40);
  if (!wr(8,0) || !wr(0x60,0xb0)) return false;
  delay(50);
  // QST QMI8658A Rev D: CTRL1 bit 0 is SensorDisable. CTRL7 bit 0 enables acceleration.
  if (!wr(2,0x40) || !wr(8,0)) return false;
  delay(10);
  if (!wr(3,0x16) || !wr(6,0x11) || !wr(8,1)) return false;
  delay(100);
  if (!wr(2,0x40)) return false;
  delay(30);
  uint8_t prev[6]={},cur[6]={};
  for (int i=0;i<6;i++) {
    delay(40);
    if (!fetchPager(0x6b,0x35,cur,6)) continue;
    if (i && memcmp(prev,cur,6)) { motionEnabled=true; break; }
    memcpy(prev,cur,6);
  }
  Serial.printf("IMU conversions=%d\n",motionEnabled);
  if (!motionEnabled) wr(8,0);
  return motionEnabled;
}
#include "PagerTilt.h"
static PagerTilt tiltState;
static unsigned wakeCount=0,sampleCount=0;
static bool readAxes(int& x,int& y,int& z) {
  uint8_t a[6];
  if (!fetchPager(0x6b,0x35,a,6)) return false;
  x=int16_t(a[0]|a[1]<<8); y=int16_t(a[2]|a[3]<<8); z=int16_t(a[4]|a[5]<<8);
  return true;
}
bool pagerRaised(bool sleeping) {
  static uint32_t last=0;
  if (!motionEnabled || !sleeping) { tiltState=PagerTilt(); return false; }
  uint32_t now=millis();
  if (now-last<75) return false;
  last=now;
  int x,y,z;
  if (!readAxes(x,y,z)) { tiltState=PagerTilt(); return false; }
  ++sampleCount;
  if (!tiltState.sample(x,y,z,now)) return false;
  ++wakeCount;
  tiltState=PagerTilt();
  return true;
}
