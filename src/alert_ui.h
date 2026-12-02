#pragma once
extra::AlertConfig alertConfig[40];extra::AlertPending alertPending[40];
int alertPage=0,alertSelected=0;bool alertFailed=false;String alertInfo;
uint32_t alertRevision=0,alertDismissed=0,alertPresented=0,alertPaintClear=0,alertPopupAfter=0,alertShownAt=0;bool alertBorder=false;
Screen alertReturn=Screen::CHANNELS;
bool writeAlerts(const String& path){FieldWriter w(path,"MPA1",40);for(const auto& c:alertConfig){uint8_t b[25];extra::encode(c,b);w.put(b,25);}return w.finish();}
bool readAlerts(const String& path,extra::AlertConfig* output){FieldReader r(path,"MPA1",40,1012);extra::AlertConfig temp[40];if(r.count!=40)r.ok=false;for(auto& c:temp){uint8_t b[25]{};r.get(b,25);if(!extra::decode(b,c))r.ok=false;}if(!r.finish())return false;memcpy(output,temp,sizeof(temp));return true;}
void loadAlerts(){for(auto& c:alertConfig)c={};for(auto& p:alertPending)p={};alertFailed=false;alertInfo="";alertRevision=alertDismissed=0;alertBorder=false;if(storageReady&&LittleFS.exists(fieldPath(".alert")))alertFailed=!readAlerts(fieldPath(".alert"),alertConfig);}
bool alertBound(int slot){return slot>=0&&slot<maxChannels&&channels[slot].length()&&haveChannelKey[slot]&&!memcmp(alertConfig[slot].key,channelKeys[slot],16);}
int pendingAlertChannel(){int best=-1;for(int i=0;i<40;i++)if(alertConfig[i].enabled&&alertBound(i)&&alertPending[i].count&&(best<0||alertPending[i].last>alertPending[best].last))best=i;return best;}
int pendingAlertCount(){int count=0;for(int i=0;i<40;i++)if(alertConfig[i].enabled&&alertBound(i))count+=alertPending[i].count;return count;}
void alertBoundary(uint8_t slot){if(slot<40)alertPending[slot]={};}
void observeAlert(const uint8_t* data,size_t size,uint32_t sequence,uint32_t offset){
  protocol::MessageView m;if(!protocol::message(data,size,m)||m.direct||m.channel>=40)return;
  // Replay uses saved intent; final channel-key validation happens after loading channels.
  if(extra::alert(alertConfig[m.channel],alertPending[m.channel],sequence,m.timestamp,offset)){alertRevision++;alertPopupAfter=millis()+800;}
}
void drawAlertConfig();
void drawAlertChannels(){screen=Screen::ALERT_CHANNELS;header("Channel alerts");auto list=activeChannels();alertPage=constrain(alertPage,0,max(0,(int(list.size())+3)/4-1));for(int row=0;row<4;row++){int n=alertPage*4+row;if(n>=int(list.size()))break;int slot=list[n];String label=String(alertConfig[slot].enabled&&alertBound(slot)?"ON ":"off ")+displayText(channels[slot]);if(alertPending[slot].count&&alertBound(slot))label+=" ("+String(alertPending[slot].count)+")";smallButton(12,42+row*32,296,28,label.c_str());}smallButton(12,177,68,28,"Prev");smallButton(84,177,68,28,"Next");smallButton(216,177,92,28,"Back");lcd.setTextColor(alertFailed?TFT_ORANGE:TFT_WHITE,BG);lcd.drawString(alertFailed?"Alert settings unreadable; alerts are off.":"Choose channels whose messages need attention.",12,215,1);}
void drawAlertConfig(){screen=Screen::ALERT_CONFIG;header("Channel alert setup");lcd.setTextColor(ACCENT,BG);lcd.drawString(displayText(channels[alertSelected]).substring(0,40),12,44,2);botCheckbox(12,77,296,"       Enable channel alerts",alertConfig[alertSelected].enabled&&alertBound(alertSelected));wrapped("Any new incoming message leaves a notice. The screen stays awake until Seen. No sound or automatic reply is sent.",12,116,4);smallButton(12,177,140,28,"View pending");smallButton(158,177,150,28,"Back");lcd.setTextColor(TFT_WHITE,BG);lcd.drawString(alertInfo.substring(0,49),12,215,1);}
void returnFromAlert(){switch(alertReturn){case Screen::CHAT:drawChat();break;case Screen::DIRECT_CHAT:drawDirectChat();break;case Screen::INBOX:drawInbox();break;case Screen::ACTIVITY:drawActivity();break;case Screen::WATCH:drawWatch();break;case Screen::TOOLS:drawTools();break;case Screen::NETWORK:drawNetwork();break;case Screen::SETTINGS:drawSettings();break;case Screen::HELP:drawHelp();break;case Screen::ARCHIVE:drawArchive();break;case Screen::ALERT_CONFIG:drawAlertConfig();break;default:drawChannels();break;}}
void drawAlertNotice(){
  screen=Screen::ALERT_NOTICE;alertShownAt=millis();header("CHANNEL ALERT");auto& p=alertPending[alertSelected];alertPresented=p.last;lcd.setTextColor(TFT_ORANGE,BG);lcd.drawString(displayText(channels[alertSelected]).substring(0,40),12,44,2);lcd.setTextColor(TFT_WHITE,BG);lcd.drawString(String(p.count)+" incoming message(s); "+fieldUtc(p.time),12,70,1);
  Reply frame{};ChatMessage m;if(p.offset!=0xffffffffu&&readJournalAt(p.offset,frame)&&savedChat(frame,m))wrapped(displayText(m.text),12,92,5);else wrapped("Message is pending. Open the channel to read the available history.",12,92,4);
  smallButton(12,177,92,28,"View");smallButton(110,177,92,28,"Seen");smallButton(208,177,100,28,"Later");lcd.setTextColor(TFT_WHITE,BG);lcd.drawString(alertInfo.length()?alertInfo.substring(0,49):"Seen clears this notice locally; it sends nothing.",12,215,1);
}
void enableChannelAlert(){
  int i=alertSelected;if(!ready||!haveChannelKey[i]||storageBlocked){alertInfo="Connect and check storage before enabling.";drawAlertConfig();return;}
  auto old=alertConfig[i];auto& c=alertConfig[i];bool on=c.enabled&&alertBound(i);
  if(on&&alertPending[i].count){alertInfo="Use View pending > Seen before switching off.";drawAlertConfig();return;}
  c.enabled=!on;if(c.enabled){memcpy(c.key,channelKeys[i],16);c.armed=incomingSequence;c.ack=incomingSequence;}
  bool ok=fixtureMode||writeAlerts(fieldPath(".alert"));if(!ok){c=old;alertInfo="Not saved; previous setting kept.";}else {alertFailed=false;alertPending[i]={};alertInfo=c.enabled?"On for new messages; saved for restart.":"Off; saved for restart.";}drawAlertConfig();
}
bool acknowledgeAlert(){int i=alertSelected;uint32_t before=alertConfig[i].ack;alertConfig[i].ack=max(before,alertPresented);bool ok=fixtureMode||writeAlerts(fieldPath(".alert"));if(!ok){alertConfig[i].ack=before;alertInfo="Not saved; this notice is still pending.";drawAlertNotice();return false;}if(alertPending[i].last<=alertPresented)alertPending[i]={};alertDismissed=alertRevision;alertInfo="";return true;}
bool alertTouch(int x,int y){
  if(screen==Screen::ALERT_CHANNELS){auto list=activeChannels();if(x>=12&&x<=308&&y>=42&&y<170&&(y-42)%32<28){int i=alertPage*4+(y-42)/32;if(i<int(list.size())){alertSelected=list[i];alertInfo="";drawAlertConfig();}}else if(y>=177&&y<=205){if(x>=12&&x<=80){alertPage--;drawAlertChannels();}else if(x>=84&&x<=152){alertPage++;drawAlertChannels();}else if(x>=216&&x<=308)drawTools();}return true;}
  if(screen==Screen::ALERT_CONFIG){if(x>=12&&x<=308&&y>=77&&y<=105)enableChannelAlert();else if(y>=177&&y<=205){if(x>=12&&x<=152){if(alertBound(alertSelected)&&alertPending[alertSelected].count){alertReturn=screen;alertInfo="";drawAlertNotice();}else {alertInfo="No pending alert on this channel.";drawAlertConfig();}}else if(x>=158&&x<=308)drawAlertChannels();}return true;}
  if(screen==Screen::ALERT_NOTICE){if(millis()-alertShownAt<300)return true;if(y>=177&&y<=205){if(x>=12&&x<=104){if(draft.length()&&(composingDirect||currentChannel!=alertSelected)){alertInfo="Finish your current draft before changing chat.";drawAlertNotice();}else {currentChannel=alertSelected;composingDirect=false;resetChatView=true;alertDismissed=alertRevision;drawChat();}}else if(x>=110&&x<=202){if(acknowledgeAlert())returnFromAlert();}else if(x>=208&&x<=308){alertDismissed=alertRevision;alertInfo="";returnFromAlert();}}return true;}return false;
}
bool alertIdleScreen(){return screen==Screen::CHANNELS||messageScreen()||screen==Screen::ACTIVITY||screen==Screen::WATCH||screen==Screen::TOOLS||screen==Screen::NETWORK||screen==Screen::SETTINGS||screen==Screen::HELP||(screen==Screen::ARCHIVE&&!archiveScanning);}
void tickAlerts(){
  if(fixtureMode||!ready)return;int slot=pendingAlertChannel();bool have=slot>=0;
  if(have){lastTouchAt=millis();if(displayDimmed){displayDimmed=false;ledcWrite(7,brightness);}if(screen==Screen::ALERT_NOTICE&&alertPending[alertSelected].last!=alertPresented)drawAlertNotice();
    else if(!pressed&&!touch.touched()&&int32_t(millis()-alertPopupAfter)>=0&&alertRevision!=alertDismissed&&alertIdleScreen()){alertSelected=slot;alertReturn=screen;alertInfo="";drawAlertNotice();}}
  bool border=have&&((millis()/900)%2==0);if(border!=alertBorder||alertPaintClear!=lcd.clears()){if(have||alertBorder){uint16_t color=border?TFT_RED:BG;lcd.fillRect(0,0,320,2,color);lcd.fillRect(0,238,320,2,color);lcd.fillRect(0,0,2,240,color);lcd.fillRect(318,0,2,240,color);}alertBorder=border;alertPaintClear=lcd.clears();}
}
bool alertUiSelfTest(){
  if(!fixtureMode||client)return false;Screen old=screen;auto c=alertConfig[0];auto p=alertPending[0];int selected=alertSelected;bool wasReady=ready;uint8_t oldMax=maxChannels;String ch=channels[0];uint8_t key[16];memcpy(key,channelKeys[0],16);bool had=haveChannelKey[0];uint32_t seq=incomingSequence;
  ready=true;maxChannels=max(uint8_t(1),maxChannels);channels[0]="Fixture";memset(channelKeys[0],7,16);haveChannelKey[0]=true;alertSelected=0;alertConfig[0]={};alertPending[0]={};incomingSequence=10;enableChannelAlert();bool ok=alertConfig[0].enabled&&alertBound(0)&&alertConfig[0].armed==10;
  uint8_t packet[]={8,0,0,0,1,0,0,0,'A',':',' ','x'};observeAlert(packet,sizeof(packet),11,0xffffffffu);ok=ok&&pendingAlertChannel()==0&&alertPending[0].count==1;drawAlertNotice();ok=ok&&screen==Screen::ALERT_NOTICE&&acknowledgeAlert()&&alertPending[0].count==0;
  alertConfig[0]=c;alertPending[0]=p;alertSelected=selected;ready=wasReady;maxChannels=oldMax;channels[0]=ch;memcpy(channelKeys[0],key,16);haveChannelKey[0]=had;incomingSequence=seq;screen=old;alertInfo="";alertRevision=alertDismissed=0;return ok;
}
bool alertStorageSelfTest(){
  auto saved=std::unique_ptr<extra::AlertConfig[]>(new(std::nothrow) extra::AlertConfig[40]);if(!saved)return false;memcpy(saved.get(),alertConfig,sizeof(alertConfig));String before=journalPath;journalPath="/meshpilot-alert-fixture.log";
  for(int i=0;i<40;i++){auto& c=alertConfig[i];c={};c.enabled=i%2;c.armed=i*10;c.ack=i*10+5;memset(c.key,i+1,16);}bool ok=writeAlerts(fieldPath(".alert"));for(auto& c:alertConfig)c={};ok=readAlerts(fieldPath(".alert"),alertConfig)&&ok;for(int i=0;i<40;i++)ok=ok&&alertConfig[i].enabled==bool(i%2)&&alertConfig[i].ack==uint32_t(i*10+5)&&alertConfig[i].key[15]==i+1;
  File f=LittleFS.open(fieldPath(".alert"),"r+");if(f){f.seek(25);f.write(uint8_t(3));f.close();}else ok=false;ok=!readAlerts(fieldPath(".alert"),alertConfig)&&ok;LittleFS.remove(fieldPath(".alert"));memcpy(alertConfig,saved.get(),sizeof(alertConfig));journalPath=before;return ok;
}
