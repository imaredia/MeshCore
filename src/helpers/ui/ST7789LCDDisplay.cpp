#include "ST7789LCDDisplay.h"

#ifndef PIN_TFT_MISO
  #define PIN_TFT_MISO -1
#endif

#ifndef DISPLAY_ROTATION
  #define DISPLAY_ROTATION 3
#endif

#ifndef DISPLAY_SCALE_X
  #define DISPLAY_SCALE_X 2.5f // 320 / 128
#endif

#ifndef DISPLAY_SCALE_Y
  #define DISPLAY_SCALE_Y 3.75f // 240 / 64
#endif

#define DISPLAY_WIDTH 240
#define DISPLAY_HEIGHT 320

bool ST7789LCDDisplay::i2c_probe(TwoWire& wire, uint8_t addr) {
  return true;
}

// Color scheme
ColorVal UIColor::window_bkg = ST77XX_WHITE;
ColorVal UIColor::title_bkg = ST77XX_BLUE;
ColorVal UIColor::title_txt = ST77XX_WHITE;
ColorVal UIColor::primary_txt = ST77XX_BLACK;
ColorVal UIColor::secondary_txt = (18 << 11) | (36 << 5) | 18;  // mid-gray
ColorVal UIColor::warning_txt = ST77XX_ORANGE;
ColorVal UIColor::popup_bkg = ST77XX_CYAN;
ColorVal UIColor::popup_txt = ST77XX_BLACK;
ColorVal UIColor::corp_blue = 0x001A;

#ifdef PAGER_ENHANCED
int pagerLevel=100;
static bool attached=false;
static void plainBacklight(bool on) {
  if (attached) { ledcDetachPin(PIN_TFT_LEDA_CTL); attached=false; }
  pinMode(PIN_TFT_LEDA_CTL,OUTPUT);
  digitalWrite(PIN_TFT_LEDA_CTL,on?HIGH:LOW);
}
void pagerBrightness(int percent) {
  pagerLevel=constrain(percent,1,100);
  if (pagerLevel==100) { plainBacklight(true); return; }
  if (!attached && !ledcSetup(6,1000,8)) { pagerLevel=100; plainBacklight(true); return; }
  ledcWrite(6,255*pagerLevel/100);
  if (!attached) { ledcAttachPin(PIN_TFT_LEDA_CTL,6); attached=true; }
}
#endif
bool ST7789LCDDisplay::begin() {
  if (!_isOn) {
    if (_peripher_power) _peripher_power->claim();

    if (PIN_TFT_LEDA_CTL != -1) {
      pinMode(PIN_TFT_LEDA_CTL, OUTPUT);
      digitalWrite(PIN_TFT_LEDA_CTL, HIGH);
    }

    // Im not sure if this is just a t-deck problem or not, if your display is slow try this.
    #if defined(LILYGO_TDECK) || defined(HELTEC_LORA_V4_TFT) || defined(HELTEC_V4_R8_TFT) || defined(ATTAKY_CORE)
      displaySPI.begin(PIN_TFT_SCL, PIN_TFT_MISO, PIN_TFT_SDA, PIN_TFT_CS);
    #endif

    display.init(DISPLAY_WIDTH, DISPLAY_HEIGHT);
    display.setRotation(DISPLAY_ROTATION);

    display.setSPISpeed(40e6);

    display.fillScreen(ST77XX_BLACK);
    display.setTextColor(ST77XX_WHITE);
    display.setTextSize(2 * DISPLAY_SCALE_X); 
    display.cp437(true); // Use full 256 char 'Code Page 437' font
  
#ifdef PAGER_ENHANCED
    rendering = validFrame = false;
    if (display.width()==320 && display.height()==240 && psramFound()) {
      frame.allocate();
      if (frame.getBuffer() && !previous)
        previous=(uint16_t*)ps_malloc(320*240*sizeof(uint16_t));
    }
    Serial.printf("Attaky: LCD %dx%d canvas=%d cache=%d\n",display.width(),display.height(),frame.getBuffer()!=nullptr,previous!=nullptr);
    pagerBrightness(pagerLevel);
#endif
    _isOn = true;
  }

  return true;
}

void ST7789LCDDisplay::turnOn() {
  ST7789LCDDisplay::begin();
}

void ST7789LCDDisplay::turnOff() {
  if (_isOn) {
#ifdef PAGER_ENHANCED
    plainBacklight(true);
#endif
    if (PIN_TFT_LEDA_CTL != -1) {
      digitalWrite(PIN_TFT_LEDA_CTL, HIGH);
    }
    if (PIN_TFT_RST != -1) {
      digitalWrite(PIN_TFT_RST, LOW);
    }
    if (PIN_TFT_LEDA_CTL != -1) {
      digitalWrite(PIN_TFT_LEDA_CTL, LOW);
    }
    _isOn = false;

    if (_peripher_power) _peripher_power->release();
  }
}

void ST7789LCDDisplay::clear() {
#ifdef PAGER_ENHANCED
  if (!rendering) validFrame=false;
#endif
  surface().fillScreen(ST77XX_BLACK);
}

void ST7789LCDDisplay::startFrame(ColorVal bkg) {
#ifdef PAGER_ENHANCED
  rendering = frame.getBuffer()!=nullptr;
#endif
  surface().fillScreen(bkg);
  surface().setTextColor(_color = UIColor::primary_txt);
  surface().setTextSize(1 * DISPLAY_SCALE_X); // This one affects size of Please wait... message
  surface().cp437(true); // Use full 256 char 'Code Page 437' font
}

void ST7789LCDDisplay::setTextSize(int sz) {
  surface().setTextSize(sz * DISPLAY_SCALE_X);
}

void ST7789LCDDisplay::setColor(ColorVal c) {
  surface().setTextColor(_color = c);
}

void ST7789LCDDisplay::setCursor(int x, int y) {
  surface().setCursor(x * DISPLAY_SCALE_X, y * DISPLAY_SCALE_Y);
}

void ST7789LCDDisplay::print(const char* str) {
  surface().print(str);
}

void ST7789LCDDisplay::fillRect(int x, int y, int w, int h) {
  surface().fillRect(x * DISPLAY_SCALE_X, y * DISPLAY_SCALE_Y, w * DISPLAY_SCALE_X, h * DISPLAY_SCALE_Y, _color);
}

void ST7789LCDDisplay::drawRect(int x, int y, int w, int h) {
  surface().drawRect(x * DISPLAY_SCALE_X, y * DISPLAY_SCALE_Y, w * DISPLAY_SCALE_X, h * DISPLAY_SCALE_Y, _color);
}

void ST7789LCDDisplay::drawXbm(int x, int y, const uint8_t* bits, int w, int h) {
  uint8_t byteWidth = (w + 7) / 8;

  for (int j = 0; j < h; j++) {
    for (int i = 0; i < w; i++) {
      uint8_t byte = bits[j * byteWidth + i / 8];
      bool pixelOn = byte & (0x80 >> (i & 7));

      if (pixelOn) {
        for (int dy = 0; dy < DISPLAY_SCALE_X; dy++) {
          for (int dx = 0; dx < DISPLAY_SCALE_X; dx++) {
            surface().drawPixel(x * DISPLAY_SCALE_X + i * DISPLAY_SCALE_X + dx, y * DISPLAY_SCALE_Y + j * DISPLAY_SCALE_X + dy, _color);
          }
        }
      }
    }
  }
}

uint16_t ST7789LCDDisplay::getTextWidth(const char* str) {
  int16_t x1, y1;
  uint16_t w, h;
  surface().getTextBounds(str, 0, 0, &x1, &y1, &w, &h);

  return w / DISPLAY_SCALE_X;
}

void ST7789LCDDisplay::endFrame() {
#ifdef PAGER_ENHANCED
  if (!rendering) return;
  rendering=false;
  uint16_t* pixels=frame.getBuffer();
  constexpr int width=320, height=240;
  if (!previous || !validFrame) {
    display.drawRGBBitmap(0,0,pixels,width,height);
    if (previous) {
      memcpy(previous,pixels,width*height*sizeof(uint16_t));
      validFrame=true;
    }
    return;
  }
  // Never clear the panel between frames. Transmit completed pixel spans only.
  unsigned changedRows=0;
  for (int y=0; y<height; ++y) {
    auto src=pixels+y*width;
    auto dst=previous+y*width;
    if (!memcmp(src,dst,width*sizeof(uint16_t))) continue;
    int left=0, right=width-1;
    while (src[left]==dst[left]) ++left;
    while (src[right]==dst[right]) --right;
    int count=right-left+1;
    display.drawRGBBitmap(left,y,src+left,count,1);
    memcpy(dst+left,src+left,count*sizeof(uint16_t));
    ++changedRows;
  }
  static unsigned reports=0;
  if (reports<6) {
    Serial.printf("Attaky: LCD rows updated=%u/240\n",changedRows);
    ++reports;
  }
#endif
}
