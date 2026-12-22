// Included after HomeScreen is defined.
static int pagerKey(uint8_t key) { return board.buttonLevel(key); }
static MomentaryButton infoKey(38,1100,true);
static MomentaryButton advertKey(ATTAKY_BTN_R2,1100,true,false,false,pagerKey);
static MomentaryButton powerKey(ATTAKY_BTN_POWER,1000,true,false,false,pagerKey);
static MomentaryButton brighter(ATTAKY_BTN_UP,900,true,false,false,pagerKey);
static MomentaryButton dimmer(ATTAKY_BTN_DOWN,900,true,false,false,pagerKey);
static uint32_t restartAt=0;
enum PagerView { NORMAL, DETAILS, BATTERY, SETTINGS, CONFIRM_WIFI };
static PagerView panel=NORMAL;
static int selected=0;
static const char* labels[]={"Buzzer","Vibration","RGB alerts","Brightness","GPS","WiFi","Raise wake"};
extern bool pagerImuOK;
extern bool pagerRaised(bool);
extern bool pagerMotion(bool);
extern int pagerRead(int);
extern const char* pagerLocal(int,int);

extern int pagerBattery();
extern bool pagerBLE();
extern void pagerBrightness(int percent);
extern int pagerLevel;
extern bool pagerRGB;

void UITask::pagerButtons(int menu, char& key) {
  if (restartAt && int32_t(millis()-restartAt)>=0) ESP.restart();
  int b=infoKey.check(), r=advertKey.check(), p=powerKey.check();
  int up=brighter.check(), down=dimmer.check();
  if (!_display || restartAt) return;
  bool awake=_display->isOn();
  if (pagerRaised(!awake && !_locked && _node_prefs->pager_raise)) checkDisplayOn(0);
  if (_locked || menu==BUTTON_EVENT_DOUBLE_CLICK || !awake) panel=NORMAL;
  if (_locked) return;
  if (p==BUTTON_EVENT_CLICK) {
    panel=NORMAL;
    if (awake) _display->turnOff();
    else checkDisplayOn(0);
    return;
  }
  if (!menu && !b && !r && panel!=NORMAL && (key || up || down)) {
    checkDisplayOn(0);
    char k=key; key=0;

    if (panel==CONFIRM_WIFI) {
      if (k==KEY_ENTER) {
        auto err=pagerLocal(5,!pagerRead(5));
        showAlert(err?"Set WiFi via USB":"WiFi restart",1500);
      }
      panel=SETTINGS; return;
    }
    if (panel==DETAILS || panel==BATTERY) {
      if (k==KEY_ENTER) { panel=SETTINGS; selected=0; }
      else panel=panel==DETAILS?BATTERY:DETAILS;
      return;
    }
    if (up || down) { selected=(selected+(up?6:1))%7; return; }
    bool left=k==KEY_LEFT;
    if (selected==6) {
      bool enable=!_node_prefs->pager_raise;
      if (pagerMotion(enable) || !enable) {
        _node_prefs->pager_raise=enable;
        the_mesh->savePrefs();
      } else showAlert("Motion unavailable",1200);
    } else if (selected==5) panel=CONFIRM_WIFI;
    else if (selected==3) {
      int delta=left?(pagerLevel<=10?-1:-5):(pagerLevel<10?1:5);
      pagerBrightness(pagerLevel+delta);
    } else if (pagerLocal(selected,!pagerRead(selected))) showAlert("Unavailable",1000);
    return;
  }
  if (panel!=NORMAL && (b || menu || r)) key=0;
  if (!menu && !b && !r && !up && !down) return;
  if (menu==BUTTON_EVENT_DOUBLE_CLICK || p==BUTTON_EVENT_LONG_PRESS) return;
  bool asleep=!_display->isOn();
  checkDisplayOn(0);
  _alert_expiry=0;
  if (menu==BUTTON_EVENT_CLICK) {
    panel=NORMAL;
    static_cast<HomeScreen*>(home)->firstPage();
    gotoHomeScreen();
  } else if (menu==BUTTON_EVENT_LONG_PRESS) {
    pagerRGB=!pagerRGB;
    _node_prefs->pager_rgb=pagerRGB;
    the_mesh->savePrefs();
    showAlert(pagerRGB ? "RGB on" : "RGB off",1000);
  } else if (b==BUTTON_EVENT_CLICK) {
    panel=panel==NORMAL?DETAILS:NORMAL;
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
  const char* titles[]={"","PAGER  1.19.0-A010","BATTERY + SYSTEM","SETTINGS    L1 EXIT","WIFI CHANGE"};
  d.drawTextCentered(64,1,titles[panel]);
  char buf[40];
  auto row=[&](int y,const char* label,const char* value){
    d.setColor(UIColor::secondary_txt); d.drawTextLeftAlign(1,y,label);
    d.setColor(UIColor::primary_txt); d.drawTextRightAlign(126,y,value);
  };
  if (panel==CONFIRM_WIFI) {
    d.setColor(UIColor::primary_txt);
    d.drawTextCentered(64,16,pagerRead(5)?"Turn WiFi off?":"Turn WiFi on?");
    d.drawTextCentered(64,24,"This restarts Pager");
    d.setColor(UIColor::corp_blue);
    d.drawTextCentered(32,44,"Cancel");
    d.drawTextCentered(96,44,"OK / Center");
    return 1000;
  }
  if (panel==SETTINGS) {
    for (int n=0;n<4;n++) {
      int i=(selected/4)*4+n,y=10+11*n;
      if (i>=7) break;
      if (i==selected) {
        d.setColor(UIColor::corp_blue);
        d.drawRect(0,y-1,127,10);
      }
      const char* val;
      if (i==3) { snprintf(buf,sizeof(buf),"- %d%% +",pagerLevel); val=buf; }
      else if (i==6) val=!pagerImuOK?"N/A":_node_prefs->pager_raise?"On":"Off";
      else val=pagerRead(i)?"On":"Off";
      d.setColor(UIColor::primary_txt);
      d.drawTextLeftAlign(4,y+1,labels[i]);
      d.drawTextRightAlign(123,y+1,val);
    }
    d.setColor(UIColor::corp_blue);
    d.drawTextCentered(64,55,selected<4?"1 / 2    Up / Down":"2 / 2    Up / Down");
    return 700;
  }
  int percent=pagerBattery();
  if (panel==BATTERY) {
    unsigned mv=board.getBattMilliVolts();
    if (percent>=0 && mv) snprintf(buf,sizeof(buf),"%d%%  %u mV",percent,mv);
    else strcpy(buf,"--");
    row(10,"Charge",buf);
    snprintf(buf,sizeof(buf),"%luh %02lum",millis()/3600000UL,(millis()/60000UL)%60);
    row(18,"Uptime",buf);
    snprintf(buf,sizeof(buf),"%d%%",pagerLevel);
    row(26,"Brightness",buf);
    row(34,"Motion",pagerImuOK?(_node_prefs->pager_raise?"Enabled":"Ready"):"Absent");
    row(42,"Radio","1.9 TCXO");
    extern int pagerMin,pagerMax;
    if (pagerMin) snprintf(buf,sizeof(buf),"%d-%d mV",pagerMin,pagerMax);
    else strcpy(buf,"Sampling");
    row(50,"Range",buf);
    d.setColor(UIColor::corp_blue);
    d.drawTextCentered(64,58,"Info       Settings");
    return 2000;
  }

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
  d.drawTextCentered(64,58,"Battery    Settings");
  return 2000;
}
