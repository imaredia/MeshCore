#include "AW9523Buttons.h"

// AW9523B register map (subset)
#define AW9523_REG_INPUT_P0   0x00
#define AW9523_REG_OUTPUT_P1  0x03
#define AW9523_REG_CONFIG_P0  0x04 // direction: 0=output, 1=input
#define AW9523_REG_CONFIG_P1  0x05
#define AW9523_REG_LEDMODE_P0 0x12 // 1=GPIO, 0=LED constant-current
#define AW9523_REG_LEDMODE_P1 0x13
#define AW9523_REG_SOFT_RESET 0x7F

void AW9523Buttons::writeReg(uint8_t reg, uint8_t val) {
  _wire->beginTransmission(_addr);
  _wire->write(reg);
  _wire->write(val);
  _wire->endTransmission();
}

uint8_t AW9523Buttons::readReg(uint8_t reg) {
  _wire->beginTransmission(_addr);
  _wire->write(reg);
  if (_wire->endTransmission() != 0) return 0xFF;
  _wire->requestFrom((int)_addr, 1);
  return _wire->available() ? _wire->read() : 0xFF;
}

bool AW9523Buttons::begin() {
  // Presence check.
  _wire->beginTransmission(_addr);
  if (_wire->endTransmission() != 0) {
    _ok = false;
    return false;
  }

  // Only change the pins owned by the Core and attached Pager.
  auto update=[&](uint8_t reg,uint8_t mask,uint8_t value){
    _wire->beginTransmission(_addr);
    _wire->write(reg);
    if (_wire->endTransmission() || _wire->requestFrom((int)_addr,1)!=1) return false;
    uint8_t next=(_wire->read() & ~mask) | (value & mask);
    _wire->beginTransmission(_addr);
    _wire->write(reg);
    _wire->write(next);
    return _wire->endTransmission()==0;
  };
  // Park motor low before enabling outputs. P13 releases touch reset.
#ifdef PAGER_ENHANCED
  const uint8_t pins=0x1f;
#else
  const uint8_t pins=0x0f;
#endif
  _ok=update(AW9523_REG_CONFIG_P0,0xff,0xff) &&
      update(AW9523_REG_OUTPUT_P1,pins,0x0f) &&
      update(AW9523_REG_LEDMODE_P1,pins,pins) &&
      update(AW9523_REG_CONFIG_P1,pins,0) &&
      (readReg(AW9523_REG_CONFIG_P1)&pins)==0 &&
      (readReg(AW9523_REG_OUTPUT_P1)&pins)==0x0f;
  return _ok;
}

uint8_t AW9523Buttons::readPressed() {
  if (!_ok) return 0;
  uint8_t raw = readReg(AW9523_REG_INPUT_P0);
  if (raw == 0xFF) return 0; // all-high = nothing pressed (or bus error)
  return (uint8_t)~raw;      // active-low -> 1 = pressed
}
