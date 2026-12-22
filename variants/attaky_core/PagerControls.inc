// Both the binary custom-variable protocol and companion CLI use these accessors.
extern int pagerLevel;
extern bool pagerRGB;
extern void pagerBrightness(int percent);
static uint32_t wifiRestartAt=0;
static const char* const pagerKeys[]={"buzzer","vibration","rgb","brightness","gps","wifi"};

static int pagerValue(NodePrefs& prefs,const char* name) {
  if (!strcasecmp(name,"buzzer")) return !prefs.buzzer_quiet;
  if (!strcasecmp(name,"vibration")) return !prefs.vibe_quiet;
  if (!strcasecmp(name,"rgb")) return pagerRGB;
  if (!strcasecmp(name,"brightness")) return pagerLevel;
  if (!strcasecmp(name,"gps")) return prefs.getGpsPrefs()->isGpsEnabled();
  if (!strcasecmp(name,"wifi")) return prefs.wifi_enabled && prefs.wifi_ssid[0];
  return -1;
}
static void pagerList(NodePrefs& prefs,char* out,size_t len) {
  size_t n=0;
  for (auto key:pagerKeys) {
    int used=snprintf(out+n,len-n,"%s%s:%d",n?",":"",key,pagerValue(prefs,key));
    if (used<0 || size_t(used)>=len-n) break;
    n+=used;
  }
}
static const char* pagerSet(MyMesh& mesh,NodePrefs& prefs,const char* name,const char* value) {
  if (!strcasecmp(name,"brightness")) {
    int level=0;
    for (const char* p=value; *p; ++p) {
      if (*p<'0' || *p>'9' || level>10) return "use 1-100";
      level=level*10+*p-'0';
    }
    if (level<1 || level>100) return "use 1-100";
    if (display.isOn()) pagerBrightness(level);
    else pagerLevel=level;
    return nullptr;
  }
  int enabled=pagerSwitchValue(value);
  if (enabled<0) return "use on, off, 1 or 0";
  if (!strcasecmp(name,"vibration") && !enabled) board.stopMotor();
  if (pagerValue(prefs,name)==enabled) return nullptr;
  if (!strcasecmp(name,"vibration")) prefs.vibe_quiet=!enabled;
  else if (!strcasecmp(name,"buzzer")) prefs.buzzer_quiet=!enabled;
  else if (!strcasecmp(name,"rgb")) {
    pagerRGB=enabled;
    prefs.pager_rgb=enabled;
  } else if (!strcasecmp(name,"gps")) {
    if (!prefs.getGpsPrefs()->setGpsEnabled(sensors,enabled)) return "GPS unavailable";
  } else if (!strcasecmp(name,"wifi")) {
    if (enabled && !prefs.wifi_ssid[0]) return "configure WiFi via USB first";
    prefs.wifi_enabled=enabled;
    wifiRestartAt=millis()+1800;
  } else return "unknown setting";
  mesh.savePrefs();
  return nullptr;
}
extern MyMesh the_mesh;
const char* pagerLocal(int index,int value) {
  return pagerSet(the_mesh,*the_mesh.getNodePrefs(),pagerKeys[index],value?"on":"off");
}
int pagerRead(int index) { return pagerValue(*the_mesh.getNodePrefs(),pagerKeys[index]); }
static bool pagerCommand(MyMesh& mesh,NodePrefs& prefs,const char* command,char* reply) {
  String line(command);
  line.trim();
  line.toLowerCase();
  if (line.startsWith("sensor ")) line.remove(0,7);
  if (line=="get custom") { pagerList(prefs,reply,100); return true; }
  if (line=="test vibration") {
    strcpy(reply,prefs.vibe_quiet ? "> muted" : board.pulseMotor() ? "> pulse" : "> busy or unavailable");
    return true;
  }
  for (auto key:pagerKeys) {
    if (line==String("get ")+key) {
      int val=pagerValue(prefs,key);
      if (!strcmp(key,"brightness")) sprintf(reply,"> %d",val);
      else strcpy(reply,val?"> on":"> off");
      return true;
    }
    String prefix=String("set ")+key+" ";
    if (line.startsWith(prefix)) {
      String value=line.substring(prefix.length());
      value.trim();
      const char* err=pagerSet(mesh,prefs,key,value.c_str());
      if (err) sprintf(reply,"Error: %s",err);
      else strcpy(reply,"OK");
      return true;
    }
  }
  return false;
}
