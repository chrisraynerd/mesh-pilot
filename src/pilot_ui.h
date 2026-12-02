#pragma once
// Original Mesh Pilot navigation and passive local-radio views.
activity::Ring<32> activityLog;
activity::Frame activityDetail;
activity::Evidence reception[16];
uint8_t receptionCount=0,activityFilter=0;
int activityPage=0,watchPage=0;
bool activityLive=true,receptionDirty=false,receptionFailed=false;
bool activityEmpty=true,watchEmpty=true;
uint32_t pilotPaintAt=0,receptionSaveAt=0;
uint16_t receptionPaintCopies=0;
uint32_t activityRows[4]{};
uint8_t watchRows[4][32]{};
bool watchRowValid[4]{};
String activityPaint[4],watchPaint[4],pilotStatusPaint;

void drawPilotStatus(){
  String value=String(ready&&linkActive?"Heltec linked":"Heltec offline")+" | Wi-Fi "+(WiFi.status()==WL_CONNECTED?"on":"off");
  lcd.fillRect(106,4,206,26,BG);lcd.setTextColor(ready&&linkActive?ACCENT:TFT_ORANGE,BG);lcd.setTextDatum(TR_DATUM);lcd.drawString(value,308,13,1);lcd.setTextDatum(TL_DATUM);pilotStatusPaint=value;
}
void drawNavigation(uint8_t selected){
  const char* names[]={"Chats","Activity","Watch","Tools"};
  for(int i=0;i<4;i++){
    uint16_t background=i==selected?PANEL:BG;lcd.fillRect(i*80,210,80,30,background);
    lcd.fillRect(i*80,210,80,2,i==selected?ACCENT:PANEL);lcd.setTextColor(i==selected?ACCENT:TFT_WHITE,background);lcd.drawCentreString(names[i],i*80+40,219,2);
  }
}
void resetActivity(){activityLog.clear();activityPage=0;activityLive=true;activityFilter=0;watchOrigin=false;}
void observeActivity(const Reply& r){
  if(fixtureMode||r.code!=0x88||r.length<4)return;
  activity::Frame f;f.at=millis();f.rssi=int8_t(r.data[2]);f.snr=int8_t(r.data[1]);activity::parse(r.data+3,r.length-3,f);activityLog.add(f);
}
bool activityMatches(const activity::Frame& f){
  return !activityFilter||(activityFilter==1&&f.valid&&(f.type==2||f.type==5))||(activityFilter==2&&f.valid&&f.type==4)||(activityFilter==3&&(!f.valid||(f.type!=2&&f.type!=5&&f.type!=4)));
}
void paintActivity(bool force=false){
  const activity::Frame* rows[32];int count=0;
  for(size_t i=0;i<activityLog.size;i++){auto* f=activityLog.newest(i);if(activityMatches(*f))rows[count++]=f;}
  if(activityEmpty!=(count==0)){force=true;activityEmpty=count==0;}
  activityPage=constrain(activityPage,0,max(0,(count+3)/4-1));
  for(int row=0;row<4;row++){
    int index=activityPage*4+row;auto* f=index<count?rows[index]:nullptr;
    String title=f?(f->valid?String(activity::typeName(f->type)):String("Unsupported / short packet")):"";
    String detail=f?String(f->rssi)+" dBm  SNR "+String(f->snr/4.0f,1)+"  "+fieldAge(f->at):"";
    String value=title+"\n"+detail;
    activityRows[row]=f?f->id:0;
    if(force||activityPaint[row]!=value){activityPaint[row]=value;int y=42+row*32;
      if(f){lcd.fillRoundRect(12,y,296,28,4,PANEL);lcd.setTextColor(ACCENT,PANEL);lcd.drawString(title,19,y+3,1);lcd.setTextColor(TFT_WHITE,PANEL);lcd.drawString(detail,19,y+16,1);}else lcd.fillRect(12,y,296,30,BG);
    }
  }
  if(!count){lcd.setTextColor(TFT_WHITE,BG);lcd.drawString(activityLog.size?"No packets match this filter.":"Waiting for packets heard by your Heltec...",12,65,1);lcd.drawString("Passive listening; this screen transmits nothing.",12,86,1);}
  lcd.fillRect(158,173,150,35,BG);lcd.setTextColor(TFT_WHITE,BG);lcd.drawString((String(count)+" stored  "+String(activityPage+1)+"/"+String(max(1,(count+3)/4))),166,179,1);lcd.drawString("Latest 32; this BLE session",158,195,1);
}
void drawActivity(){
  screen=Screen::ACTIVITY;header("Activity");
  const char* filters[]={"All","Text","Adverts","Other"};smallButton(152,4,76,26,filters[activityFilter]);smallButton(234,4,74,26,activityLive?"Pause":"Live");
  smallButton(12,177,68,27,"Older");smallButton(84,177,68,27,"Newer");paintActivity(true);drawNavigation(1);
}
void drawActivityDetail(){
  screen=Screen::ACTIVITY_DETAIL;header("Heard by Heltec");const auto& f=activityDetail;lcd.setTextColor(TFT_WHITE,BG);
  lcd.drawString((f.valid?String(activity::typeName(f.type)):String("Unsupported packet"))+" / "+String(f.bytes)+" bytes",12,43,2);
  lcd.drawString(String(f.rssi)+" dBm   SNR "+String(f.snr/4.0f,1)+" dB   "+fieldAge(f.at),12,68,1);
  if(f.valid&&f.type==9){
    wrapped("Trace packet: its path field carries signal telemetry. Trace route IDs inside the payload are not decoded here.",12,94,5);
  }else if(f.valid){
    lcd.drawString(String(activity::flood(f)?"Flood path: ":"Remaining direct route: ")+String(f.count)+" IDs; "+String(f.width)+" byte hashes",12,89,1);
    String path;for(uint8_t i=0;i<f.count;i++){if(i)path+=' ';path+=hexText(f.path+i*f.width,f.width);}
    wrapped(path.length()?path:String("No relay IDs in packet."),12,108,4);
    lcd.drawString(activity::flood(f)?"Short IDs may match several nodes.":"Direct route is not a travelled-hop count.",12,158,1);
  }else {wrapped("Unknown format or truncated packet. Signal readings are shown without guessing its route.",12,94,4);}
  smallButton(12,177,296,28,"Back to activity");lcd.setTextColor(TFT_WHITE,BG);lcd.drawString("Local RF evidence; no internet feed or delivery claim.",12,217,1);
}
std::vector<int> watchedContacts(){
  std::vector<int> list;
  for(size_t i=0;i<contacts.size();i++)if(contacts[i].flags&1)list.push_back(i);
  uint32_t now=millis();
  std::sort(list.begin(),list.end(),[now](int a,int b){const auto& x=contacts[a];const auto& y=contacts[b];if(x.seen!=y.seen)return x.seen;if(x.seen&&x.seenAt!=y.seenAt)return uint32_t(now-x.seenAt)<uint32_t(now-y.seenAt);int names=strcmp(x.name,y.name);return names?names<0:memcmp(x.key,y.key,32)<0;});return list;
}
void paintWatch(bool force=false){
  auto list=watchedContacts();watchPage=constrain(watchPage,0,max(0,int((list.size()+3)/4)-1));
  if(watchEmpty!=list.empty()){force=true;watchEmpty=list.empty();}
  for(int row=0;row<4;row++){
    int index=watchPage*4+row;const diagnostics::Contact* c=index<int(list.size())?&contacts[list[index]]:nullptr;
    watchRowValid[row]=c!=nullptr;if(c)memcpy(watchRows[row],c->key,32);
    String title=c?displayText(String(c->name)).substring(0,29):"";
    String detail=c?(c->seen?"Advert heard "+fieldAge(c->seenAt):"Saved favourite; reach unknown"):"";
    String value=title+"\n"+detail;
    if(force||watchPaint[row]!=value){watchPaint[row]=value;int y=42+row*32;
      if(c){lcd.fillRoundRect(12,y,296,28,4,PANEL);lcd.setTextColor(ACCENT,PANEL);lcd.drawString(title,19,y+3,1);lcd.setTextColor(c->seen?TFT_GREEN:TFT_WHITE,PANEL);lcd.drawString(detail,19,y+16,1);}else lcd.fillRect(12,y,296,30,BG);
    }
  }
  if(list.empty()){lcd.setTextColor(TFT_WHITE,BG);lcd.drawString(contactsParked?"Contacts return after the weather lookup.":"Add favourites from All nodes > node > Fave.",12,65,1);lcd.drawString("Saved on your Heltec; no automatic probes.",12,86,1);}
  lcd.fillRect(156,173,152,35,BG);lcd.setTextColor(TFT_WHITE,BG);lcd.drawString((String(list.size())+" watched  "+String(watchPage+1)+"/"+String(max(1,int((list.size()+3)/4)))),160,179,1);lcd.drawString("Heard does not mean online",156,195,1);
}
void drawWatch(){
  screen=Screen::WATCH;header("Watch");smallButton(224,4,84,26,"All nodes");smallButton(12,177,68,27,"Prev");smallButton(84,177,68,27,"Next");paintWatch(true);drawNavigation(2);
}
void drawTools(){
  screen=Screen::TOOLS;header(toolsPage?"More tools":"Tools");smallButton(238,4,70,26,toolsPage?"Main":"More");
  const char* names[]={"Connection","Coverage","Contacts","Channels","Bots","Setup","Alerts","Quick texts","History","Help","Heltec","Repeaters"};
  const char* hints[]={"Discover / stats / sent","Places / antenna tests","People / node details","Create / edit channels","Per-channel commands","Wi-Fi / clock / screen","Per-channel notices","Saved draft phrases","Search saved messages","Offline user guide","Identity / radio settings","Login / remote management"};
  for(int i=0;i<6;i++){int item=toolsPage*6+i;int x=12+(i%2)*152,y=42+(i/2)*54;lcd.fillRoundRect(x,y,144,48,5,PANEL);lcd.setTextColor(ACCENT,PANEL);lcd.drawCentreString(names[item],x+72,y+5,2);lcd.setTextColor(TFT_WHITE,PANEL);lcd.drawCentreString(hints[item],x+72,y+30,1);}
  drawNavigation(3);
}
activity::Evidence* findReception(uint32_t timestamp){for(uint8_t i=0;i<receptionCount;i++)if(reception[i].timestamp==timestamp)return &reception[i];return nullptr;}
void noteRepeat(uint32_t timestamp,const uint8_t* hash,uint8_t width,const Reply& r,uint32_t delay){
  if(fixtureMode)return;activity::Frame f;if(!activity::parse(r.data+3,r.length-3,f))return;
  auto* e=findReception(timestamp);if(!e){if(receptionCount==16){for(int i=1;i<16;i++)reception[i-1]=reception[i];receptionCount--;}
    e=&reception[receptionCount++];*e={};e->timestamp=timestamp;}
  activity::heard(*e,hash,width,int8_t(r.data[2]),int8_t(r.data[1]),f.count,delay);receptionDirty=true;
}
void drawReception(){
  screen=Screen::RECEPTION;header("Repeat evidence");auto* e=findReception(inspectedTimestamp);lcd.setTextColor(TFT_WHITE,BG);
  receptionPaintCopies=e?e->copies:0;
  if(e){
    lcd.drawString(String(e->copies)+" matching RF copies heard",12,43,2);lcd.drawString("First after "+String(e->firstDelay/1000.0f,1)+"s; copies counted while tracked",12,67,1);
    for(uint8_t i=0;i<e->used;i++){const auto& h=e->heard[i];int y=87+i*19;
      lcd.setTextColor(ACCENT,BG);lcd.drawString(hexText(h.hash,h.width),12,y,1);lcd.setTextColor(TFT_WHITE,BG);
      lcd.drawString(String(h.rssi)+" dBm / "+String(h.snr/4.0f,1)+" dB / "+String(h.hops)+" hops",66,y,1);
    }
    lcd.drawString(e->more?"More IDs heard; first four retained.":"IDs are path hashes, not verified node identities.",12,165,1);
  }else {wrapped("No detailed repeat readings saved for this send. New matching repeats are recorded here. Keeps the latest 16 reports for this Heltec.",12,54,6);}
  smallButton(12,181,296,28,"Back");lcd.setTextColor(receptionFailed?TFT_ORANGE:TFT_WHITE,BG);lcd.drawString(receptionFailed?"Report not safely saved; storage unavailable.":"Best local signals per ID; recipient delivery unknown.",12,220,1);
}

String receptionPath(){String p=journalPath;p.replace(".log",".rf");return p;}
bool writeReception(){
  if(!storageReady||!journalPath.length())return false;
  uint8_t bytes[649]={};memcpy(bytes,"MRF1",4);bytes[4]=receptionCount;
  for(uint8_t i=0;i<receptionCount;i++)activity::encode(reception[i],bytes+5+i*40);
  size_t n=9+receptionCount*40;protocol::write32(bytes+n-4,terminal_tools::checksum(bytes,n-4));
  String p=receptionPath(),tmp=p+".tmp";File f=LittleFS.open(tmp,"w");bool ok=f&&f.write(bytes,n)==n;if(f){f.flush();f.close();}if(ok)ok=LittleFS.rename(tmp,p);if(!ok)LittleFS.remove(tmp);return ok;
}
bool readReception(){
  receptionCount=0;File f=LittleFS.open(receptionPath(),"r");if(!f)return true;uint8_t bytes[649];size_t n=f.size();
  bool ok=n>=9&&n<=sizeof(bytes)&&f.read(bytes,n)==n;f.close();
  if(!ok||memcmp(bytes,"MRF1",4)||bytes[4]>16||n!=size_t(9+40*bytes[4])||protocol::read32(bytes+n-4)!=terminal_tools::checksum(bytes,n-4))return false;
  for(uint8_t i=0;i<bytes[4];i++){
    if(!activity::decode(bytes+5+i*40,40,reception[i]))return false;
    for(uint8_t j=0;j<i;j++)if(reception[j].timestamp==reception[i].timestamp)return false;
  }receptionCount=bytes[4];return true;
}
void saveReception(){if(!receptionDirty)return;receptionFailed=!writeReception();if(!receptionFailed)receptionDirty=false;receptionSaveAt=millis();}
void loadReception(){receptionDirty=false;receptionFailed=storageReady?!readReception():true;receptionSaveAt=millis();}
void pilotStatus(){Serial.printf("Pilot status: frames=%u; reports=%u; dirty=%d; storeFailed=%d; heap=%u; largest=%u\n",unsigned(activityLog.size),unsigned(receptionCount),receptionDirty,receptionFailed,ESP.getFreeHeap(),unsigned(heap_caps_get_largest_free_block(MALLOC_CAP_8BIT)));}
void tickPilot(){
  if(receptionDirty&&millis()-receptionSaveAt>=3000)saveReception();
  if(millis()-pilotPaintAt<1000||pressed)return;pilotPaintAt=millis();
  if(screen==Screen::ACTIVITY&&activityLive&&activityPage==0)paintActivity();
  else if(screen==Screen::WATCH)paintWatch();
  else if(screen==Screen::RECEPTION){auto* e=findReception(inspectedTimestamp);if(e&&e->copies!=receptionPaintCopies)drawReception();}
  else if(screen==Screen::CHANNELS){String old=pilotStatusPaint;String value=String(ready&&linkActive?"Heltec linked":"Heltec offline")+" | Wi-Fi "+(WiFi.status()==WL_CONNECTED?"on":"off");if(value!=old)drawPilotStatus();}
}
bool pilotTouch(int x,int y){
  bool main=screen==Screen::CHANNELS||screen==Screen::ACTIVITY||screen==Screen::WATCH||screen==Screen::TOOLS;
  if(main&&y>=210&&y<240){switch(constrain(x/80,0,3)){case 0:drawChannels();break;case 1:drawActivity();break;case 2:drawWatch();break;case 3:drawTools();break;}return true;}
  if(screen==Screen::TOOLS){if(x>=238&&x<=308&&y>=4&&y<=30){toolsPage=1-toolsPage;drawTools();return true;}if(x>=12&&x<308&&y>=42&&y<204&&(x-12)%152<144&&(y-42)%54<48){int item=toolsPage*6+((y-42)/54)*2+(x-12)/152;
    switch(item){case 0:drawNetwork();break;case 1:drawCoverage();break;case 2:drawDirectPicker();if(!contactsLoaded)requestContacts(true);break;case 3:drawChannelSlots();break;case 4:drawBotChannels();break;case 5:drawSettings();batteryWanted=true;break;case 6:drawAlertChannels();break;case 7:drawQuickTexts();break;case 8:startArchive();break;case 9:drawHelp();break;case 10:drawHeltecSetup();break;case 11:nodeFilter=2;drawNodes();if(!contactsLoaded)requestContacts();break;}}return true;}
  if(screen==Screen::ACTIVITY){
    if(y>=4&&y<=30){if(x>=152&&x<=228){activityFilter=(activityFilter+1)%4;activityPage=0;drawActivity();}else if(x>=234&&x<=308){activityLive=!activityLive;if(activityLive)activityPage=0;drawActivity();}}
    else if(y>=42&&y<170&&x>=12&&x<=308&&(y-42)%32<28){uint32_t id=activityRows[(y-42)/32];for(size_t i=0;i<activityLog.size;i++){auto* f=activityLog.newest(i);if(f->id==id){activityDetail=*f;activityLive=false;drawActivityDetail();break;}}}
    else if(y>=177&&y<=204){if(x>=12&&x<=80){activityPage++;activityLive=false;drawActivity();}else if(x>=84&&x<=152){activityPage--;activityLive=false;drawActivity();}}return true;
  }
  if(screen==Screen::ACTIVITY_DETAIL){if(y>=177&&y<=205&&x>=12&&x<=308)drawActivity();return true;}
  if(screen==Screen::WATCH){
    if(y>=4&&y<=30&&x>=224&&x<=308){drawNodes();if(!contactsLoaded)requestContacts();}
    else if(y>=42&&y<170&&x>=12&&x<=308&&(y-42)%32<28){int row=(y-42)/32;if(watchRowValid[row])for(size_t i=0;i<contacts.size();i++)if(!memcmp(watchRows[row],contacts[i].key,32)){nodeSelected=i;contactsForDirect=false;watchOrigin=true;managementInfo="";drawNode();break;}}
    else if(y>=177&&y<=204){if(x>=12&&x<=80){watchPage--;drawWatch();}else if(x>=84&&x<=152){watchPage++;drawWatch();}}return true;
  }
  if(screen==Screen::NODE&&watchOrigin&&x>=208&&x<=308&&y>=177&&y<=205){drawWatch();return true;}
  if(screen==Screen::MESSAGE_DETAIL&&y>=4&&y<=30&&x>=164&&x<=218){auto* r=findSendResult(inspectedTimestamp);if(r&&!r->direct&&(!detailHasMessage||detailMessage.outgoing)){drawReception();}return true;}
  if(screen==Screen::RECEPTION){if(y>=181&&y<=209&&x>=12&&x<=308)drawMessageDetail();return true;}
  return false;
}
bool receptionStorageSelfTest(){
  if(!storageReady||receptionDirty||fixtureMode)return false;
  String savedPath=journalPath;activity::Evidence saved[16];memcpy(saved,reception,sizeof(saved));uint8_t savedCount=receptionCount;bool failed=receptionFailed;
  journalPath="/meshpilot-rf-fixture.log";receptionCount=1;reception[0]={};reception[0].timestamp=42;uint8_t id[3]={0x21,0,0};activity::heard(reception[0],id,1,-104,12,2,500);
  bool ok=writeReception()&&readReception()&&receptionCount==1&&reception[0].copies==1&&reception[0].heard[0].rssi==-104;
  File f=LittleFS.open(receptionPath(),"r+");if(f){f.seek(9);f.write(uint8_t(0xff));f.close();}else ok=false;
  ok=!readReception()&&receptionCount==0&&ok;LittleFS.remove(receptionPath());if(LittleFS.exists(receptionPath()+".tmp"))LittleFS.remove(receptionPath()+".tmp");
  journalPath=savedPath;memcpy(reception,saved,sizeof(saved));receptionCount=savedCount;receptionFailed=failed;return ok;
}
bool pilotUiSelfTest(){
  // Startup-only invented fixtures; exercise navigation and stable row identity.
  if(!fixtureMode||contacts.size()||activityLog.size||receptionCount)return false;
  Screen original=screen;int selectedNode=nodeSelected;uint32_t stamp=inspectedTimestamp;
  activity::Frame f;uint8_t raw[]={0x15,1,0x42,9};activity::parse(raw,sizeof(raw),f);f.at=millis();f.rssi=-105;f.snr=8;activityLog.add(f);
  raw[0]=0x11;activity::parse(raw,sizeof(raw),f);activityLog.add(f);
  drawChannels();bool ok=pilotTouch(120,225)&&screen==Screen::ACTIVITY&&activityRows[0]==2;
  ok=pilotTouch(180,17)&&activityFilter==1&&activityRows[0]==1&&ok;
  ok=pilotTouch(40,52)&&screen==Screen::ACTIVITY_DETAIL&&activityDetail.type==5&&ok;
  ok=pilotTouch(40,188)&&screen==Screen::ACTIVITY&&ok;
  diagnostics::Contact c{};c.saved=true;c.flags=1;c.type=2;c.key[0]=0x21;strcpy(c.name,"Hill fixture");contacts.push_back(c);
  ok=pilotTouch(200,225)&&screen==Screen::WATCH&&watchRowValid[0]&&ok;
  ok=pilotTouch(30,52)&&screen==Screen::NODE&&watchOrigin&&nodeSelected==0&&ok;
  ok=pilotTouch(250,188)&&screen==Screen::WATCH&&ok;
  ok=pilotTouch(280,225)&&screen==Screen::TOOLS&&ok;
  // Lower-right card opens Setup without sending any radio commands.
  ok=pilotTouch(250,168)&&screen==Screen::SETTINGS&&ok;
  contacts.clear();nodeSelected=selectedNode;inspectedTimestamp=stamp;resetActivity();screen=original;return ok;
}

bool entryDisplaySelfTest(){
  if(!fixtureMode||!lcd.suspended())return false;
  Screen savedScreen=screen;String savedDraft=draft,savedEdit=editText;bool savedDirect=composingDirect,savedUpper=upperCase,savedSymbols=symbols;
  int savedPurpose=textPurpose;uint8_t savedCredentials=credentialSymbols;size_t savedLimit=textLimit;
  screen=Screen::HOME;composingDirect=false;draft="";upperCase=symbols=false;drawCompose();uint32_t first=lcd.clearRequests();
  for(int i=0;i<25;i++){draft+='a';drawCompose();}bool ok=lcd.clearRequests()==first;
  draft.remove(draft.length()-1);drawCompose();draft+=' ';drawCompose();upperCase=true;drawCompose();symbols=true;drawCompose();ok=ok&&lcd.clearRequests()==first;
  screen=Screen::HOME;textPurpose=13;textLimit=63;editText="";credentialSymbols=0;drawTextEditor();first=lcd.clearRequests();
  for(int i=0;i<20;i++){editText+='x';drawTextEditor();}credentialSymbols=2;drawTextEditor();ok=ok&&lcd.clearRequests()==first;
  screen=savedScreen;draft=savedDraft;editText=savedEdit;composingDirect=savedDirect;upperCase=savedUpper;symbols=savedSymbols;textPurpose=savedPurpose;credentialSymbols=savedCredentials;textLimit=savedLimit;
  return ok;
}

bool receptionRefreshSelfTest(){
  if(!fixtureMode||client)return false;
  Screen original=screen;uint8_t oldChannel=currentChannel,oldMax=maxChannels;String old0=channels[0],old1=channels[1];
  messages.clear();incomingSequence=0;maxChannels=2;channels[0]="Fixture";channels[1]="Other";currentChannel=0;resetChatView=true;
  remember(0,false,"Alice: first",100);drawChat();uint32_t clears=lcd.clearRequests();
  remember(0,false,"Alice: second",101);refreshMessageScreen();bool ok=lcd.clearRequests()==clears&&timelineBubbles.size()==2;
  Reply other{};other.code=8;other.length=9;other.data[0]=8;other.data[1]=1;other.data[8]='x';
  for(int i=0;i<82;i++){remember(1,false,"Other: unrelated",102+i);refreshIncomingMessages(other);}
  ok=ok&&lcd.clearRequests()==clears&&timelineBubbles.empty();
  drawChannels();clears=lcd.clearRequests();remember(1,false,"Other: unread",200);refreshIncomingMessages(other);ok=ok&&lcd.clearRequests()==clears;
  drawSettings();clears=lcd.clearRequests();paintSettingsReadings();ok=ok&&lcd.clearRequests()==clears;
  bool oldEmoji=hideUnsupportedEmoji;drawTextOptions();terminalTouch(150,65);ok=ok&&hideUnsupportedEmoji!=oldEmoji;terminalTouch(150,65);ok=ok&&hideUnsupportedEmoji==oldEmoji;
  messages.clear();incomingSequence=0;timelineBubbles.clear();timelineKey="";releaseChatCanvas();resetChatView=true;
  currentChannel=oldChannel;maxChannels=oldMax;channels[0]=old0;channels[1]=old1;screen=original;return ok;
}
