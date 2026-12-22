// USB only. No network credentials in the build or debug output.
static void pagerUSB() {
  static char line[112];
  static size_t n=0;
  static bool overflow=false;
  static uint32_t last=0;
  if ((n || overflow) && millis()-last>2500) {
    memset(line,0,sizeof(line)); n=0; overflow=false;
  }
  while (Serial.available()) {
    int ch=Serial.read();
    if (ch<0) break;
    last=millis();
    if (ch!='\n') {
      if (ch==0 || ch=='\r' || n>=sizeof(line)-1) overflow=true;
      else line[n++]=char(ch);
      continue;
    }
    line[n]=0;
    NodePrefs* prefs=the_mesh.getNodePrefs();
    if (!overflow && !strcmp(line,"PAGERLIGHT?")) {
      extern int pagerLevel;
      Serial.printf("PAGERLIGHT %d %s\n",pagerLevel,prefs->buzzer_quiet?"muted":"on");
    } else if (!overflow && !strcmp(line,"PAGER?")) {
      Serial.printf("PAGER119E %s %s\n",prefs->wifi_ssid[0]?"saved":"unset",
        WiFi.status()==WL_CONNECTED?WiFi.localIP().toString().c_str():wifi_enabled?"joining":"off");
    } else if (!overflow && !strncmp(line,"PAGERSET ",9)) {
      char* ssid=line+9;
      char* sep=strchr(ssid,'\t');
      if (sep && sep>ssid && sep-ssid<=32 && strlen(sep+1)>=8 && strlen(sep+1)<=63 && !strchr(sep+1,'\t')) {
        *sep=0;
        memset(prefs->wifi_ssid,0,sizeof(prefs->wifi_ssid));
        memset(prefs->wifi_pwd,0,sizeof(prefs->wifi_pwd));
        strcpy(prefs->wifi_ssid,ssid);
        strcpy(prefs->wifi_pwd,sep+1);
        prefs->wifi_enabled=1;
        the_mesh.savePrefs();
        memset(line,0,sizeof(line));
        Serial.println("PAGER RESTART");
        Serial.flush();
        delay(100);
        ESP.restart();
      } else Serial.println("PAGER INVALID");
    }
    memset(line,0,sizeof(line)); n=0; overflow=false;
  }
}
