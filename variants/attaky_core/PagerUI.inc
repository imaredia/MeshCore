// Included after HomeScreen is defined.
static int pagerKey(uint8_t key) { return board.buttonLevel(key); }
static MomentaryButton infoKey(38,1100,true);
static MomentaryButton advertKey(ATTAKY_BTN_R2,1100,true,false,false,pagerKey);
static MomentaryButton powerKey(ATTAKY_BTN_POWER,1000,true,false,false,pagerKey);
static MomentaryButton brighter(ATTAKY_BTN_UP,900,true,false,false,pagerKey);
static MomentaryButton dimmer(ATTAKY_BTN_DOWN,900,true,false,false,pagerKey);
static uint32_t restartAt=0;
static bool infoVisible=false;
extern int pagerBattery();
extern bool pagerBLE();
extern void pagerBrightness(int percent);
extern int pagerLevel;
extern bool pagerRGB;

void UITask::pagerButtons(int menu, char& key) {
  if (restartAt && int32_t(millis()-restartAt)>=0) ESP.restart();
  int b=infoKey.check(), r=advertKey.check(), p=powerKey.check();
  int up=brighter.check(), down=dimmer.check();
  if (_locked || !_display || restartAt) return;
  if (p==BUTTON_EVENT_CLICK) {
    if (_display->isOn()) _display->turnOff();
    else checkDisplayOn(0);
    return;
  }
  if (key && infoVisible) { infoVisible=false; key=0; _next_refresh=0; }
  if (!menu && !b && !r && !up && !down) return;
  if (menu==BUTTON_EVENT_DOUBLE_CLICK || p==BUTTON_EVENT_LONG_PRESS) return;
  bool asleep=!_display->isOn();
  checkDisplayOn(0);
  _alert_expiry=0;
  if (menu==BUTTON_EVENT_CLICK) {
    infoVisible=false;
    static_cast<HomeScreen*>(home)->firstPage();
    gotoHomeScreen();
  } else if (menu==BUTTON_EVENT_LONG_PRESS) {
    pagerRGB=!pagerRGB;
    _node_prefs->pager_rgb=pagerRGB;
    the_mesh->savePrefs();
    showAlert(pagerRGB ? "RGB on" : "RGB off",1000);
  } else if (b==BUTTON_EVENT_CLICK) {
    infoVisible=!infoVisible;
  } else if (b==BUTTON_EVENT_LONG_PRESS) {
    if (!_node_prefs->wifi_ssid[0]) showAlert("Set WiFi via USB",1800);
    else {
      _node_prefs->wifi_enabled=!_node_prefs->wifi_enabled;
      the_mesh->savePrefs();
      showAlert(_node_prefs->wifi_enabled ? "WiFi on: reboot" : "WiFi off: reboot",1000);
      restartAt=millis()+1100;
    }
  } else if (r==BUTTON_EVENT_LONG_PRESS) toggleGPS();
  else if (r==BUTTON_EVENT_CLICK && !asleep) {
    auto pkt=_node_prefs->advert_loc_policy==ADVERT_LOC_NONE
      ? the_mesh->createSelfAdvert(_node_prefs->node_name)
      : the_mesh->createSelfAdvert(_node_prefs->node_name,_sensors->node_lat,_sensors->node_lon);
    if (pkt) the_mesh->sendZeroHop(pkt);
    showAlert(pkt ? "Local advert sent" : "Advert failed",1000);
  } else if (up || down) {
    int level=pagerLevel;
    if (up==BUTTON_EVENT_LONG_PRESS) level=100;
    else if (down==BUTTON_EVENT_LONG_PRESS) level=80;
    else if (up) level+=level<10 ? 1 : 5;
    else level-=level<=10 ? 1 : 5;
    pagerBrightness(level);
    char label[26];
    snprintf(label,sizeof(label),"Brightness %d%%",pagerLevel);
    showAlert(label,750);
  }
}

int UITask::pagerInfo() {
  auto& d=*_display;
  d.setTextSize(1);
  d.setColor(UIColor::title_bkg);
  d.fillRect(0,0,128,8);
  d.setColor(UIColor::title_txt);
  d.drawTextCentered(64,1,"PAGER   1.19.0 ENH");
  char buf[40];
  auto row=[&](int y,const char* label,const char* value){
    d.setColor(UIColor::secondary_txt); d.drawTextLeftAlign(1,y,label);
    d.setColor(UIColor::primary_txt); d.drawTextRightAlign(126,y,value);
  };
  int percent=pagerBattery();
  if (percent>=0) snprintf(buf,sizeof(buf),"%d%%",percent);
  else snprintf(buf,sizeof(buf),"%u mV",unsigned(getBattMilliVolts()));
  row(9,"Battery",buf);
  row(16,"Bluetooth",pagerBLE()?"Connected":"Idle");
  bool online=WiFi.status()==WL_CONNECTED;
  row(23,"WiFi",online?"Online":!_node_prefs->wifi_ssid[0]?"Not set":_node_prefs->wifi_enabled?"Joining":"Off");
  row(30,"IP",online?WiFi.localIP().toString().c_str():"--");
  auto loc=sensors.getLocationProvider();
  snprintf(buf,sizeof(buf),"%ld sats",loc?long(loc->satellitesCount()):0L);
  row(37,"GPS",getGPSState()?buf:"Off");
  snprintf(buf,sizeof(buf),"%.3f MHz",_node_prefs->freq);
  row(44,"Radio",buf);
  snprintf(buf,sizeof(buf),"%d dBm",int(_node_prefs->tx_power_dbm));
  row(51,"TX setting",buf);
  d.setColor(UIColor::corp_blue);
  snprintf(buf,sizeof(buf),"RGB %s  Vibe %s",pagerRGB?"on":"off",_node_prefs->vibe_quiet?"off":"on");
  d.drawTextCentered(64,58,buf);
  return 2000;
}
