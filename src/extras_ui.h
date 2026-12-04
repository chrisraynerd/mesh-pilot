#pragma once
// Offline conveniences. Reading saved records never dequeues the radio or sends.
std::unique_ptr<char[][121]> quickTexts;int quickPage=0,quickSelected=0;bool quickFromCompose=false,quickFailed=false;String quickInfo;
int helpPage=0;
const char* const quickDefaults[]={"I'm safe.","Please contact me.","I'm on my way.","I've arrived.","Please confirm you received this.","I need assistance. Please reply.","Meet at the agreed location.","I will check in again later."};
bool writeQuick(const String& path){FieldWriter w(path,"MPQ1",8);if(!quickTexts)return false;for(int i=0;i<8;i++)w.put(reinterpret_cast<const uint8_t*>(quickTexts[i]),121);return w.finish();}
bool readQuick(const String& path,char (*out)[121]){if(!out)return false;FieldReader r(path,"MPQ1",8,980);char temp[8][121]{};if(r.count!=8)r.ok=false;for(auto& q:temp){r.get(reinterpret_cast<uint8_t*>(q),121);if(!extra::phrase(q))r.ok=false;}if(!r.finish())return false;memcpy(out,temp,sizeof(temp));return true;}
void loadExtras(){quickTexts.reset();quickFailed=false;quickInfo="";}
bool ensureQuick(){if(quickTexts)return true;quickTexts.reset(new(std::nothrow) char[8][121]{});if(!quickTexts){quickInfo="Low memory; close and retry shortly.";return false;}for(int i=0;i<8;i++)strncpy(quickTexts[i],quickDefaults[i],120);if(storageReady&&LittleFS.exists(fieldPath(".quick")))quickFailed=!readQuick(fieldPath(".quick"),quickTexts.get());return true;}

void drawQuickTexts(bool fromCompose){quickFromCompose=fromCompose;bool have=ensureQuick();screen=Screen::QUICK_TEXTS;header(fromCompose?"Add quick text":"Saved quick texts");quickPage=constrain(quickPage,0,1);for(int row=0;have&&row<4;row++){int i=quickPage*4+row;smallButton(12,42+row*32,296,28,(String(i+1)+": "+String(quickTexts[i])).c_str());}smallButton(12,177,68,28,"Prev");smallButton(84,177,68,28,"Next");smallButton(216,177,92,28,"Back");lcd.setTextColor(quickFailed?TFT_ORANGE:TFT_WHITE,BG);lcd.drawString(!have?quickInfo:quickFailed?String("Saved phrases unreadable; defaults shown."):String("Choose a phrase. Nothing sends automatically."),12,215,1);}
void drawQuickDetail(){if(!ensureQuick()){drawQuickTexts(quickFromCompose);return;}screen=Screen::QUICK_DETAIL;header(("Quick text "+String(quickSelected+1)).c_str());wrapped(quickTexts[quickSelected],12,48,7);smallButton(12,177,92,28,"Edit");smallButton(110,177,92,28,"Use");smallButton(208,177,100,28,"Back");lcd.setTextColor(TFT_WHITE,BG);lcd.drawString(quickInfo.length()?quickInfo.substring(0,49):"Use adds to your draft; you still press Send.",12,215,1);}
bool useQuick(){if(!ensureQuick())return false;std::string next;if(!quickFromCompose){quickInfo="Open Write > Quick to choose a recipient first.";return false;}if(!extra::append(draft.c_str(),quickTexts[quickSelected],next)){quickInfo="Not enough room; shorten your draft first.";return false;}draft=next.c_str();drawCompose();return true;}
struct ArchiveHit {uint32_t offset=0,time=0;uint8_t channel=255;bool direct=false,outgoing=false;char preview[49]{};};
std::unique_ptr<ArchiveHit[]> archiveHits;uint8_t archiveSize=0,archiveFilter=0;int archivePage=0,archiveSelected=-1,archiveTextPage=0;
File archiveFile;uint32_t archiveEnd=0,archiveMatched=0,archiveByChannel[40]{},archivePaintAt=0;bool archiveScanning=false;
String archiveQuery,archiveRadio,archiveInfo;ChatMessage archiveMessage;uint32_t archiveMessageOffset=0;
void stopArchive(){if(archiveFile)archiveFile.close();archiveScanning=false;}
bool readJournalAt(uint32_t offset,Reply& frame){if(!storageReady)return false;File f=LittleFS.open(journalPath,"r");if(!f||offset>=f.size()||!f.seek(offset)){if(f)f.close();return false;}uint8_t b[2]{};bool ok=f.read(b,2)==2;size_t n=b[0]|size_t(b[1])<<8;ok=ok&&n&&n<=256&&f.read(frame.data,n)==n;f.close();if(!ok)return false;frame.code=frame.data[0];frame.length=n;return true;}
bool savedChat(const Reply& frame,ChatMessage& m){extra::Saved v;if(!extra::saved(frame.data,frame.length,v))return false;m={v.channel,v.direct,packetRawText(frame.data+v.text,frame.length-v.text),v.time,{},v.outgoing,0};memcpy(m.peer,v.peer,6);if(v.outgoing)m.text="Me: "+m.text;return true;}
void paintArchive(bool force=false){
  static String old[4],footer;archivePage=constrain(archivePage,0,max(0,(int(archiveSize)+3)/4-1));
  for(int row=0;row<4;row++){int i=int(archiveSize)-1-(archivePage*4+row);String title,body;if(i>=0){auto& h=archiveHits[i];title=fieldUtc(h.time)+(h.outgoing?" sent ":" received ")+(h.direct?"DM":String("ch ")+String(h.channel+1));body=h.preview;}String value=title+"\n"+body;if(force||old[row]!=value){old[row]=value;int y=43+row*31;lcd.fillRect(12,y,296,30,BG);if(i>=0){lcd.fillRoundRect(12,y,296,28,4,PANEL);lcd.setTextColor(ACCENT,PANEL);lcd.drawString(title.substring(0,48),18,y+2,1);lcd.setTextColor(TFT_WHITE,PANEL);lcd.drawString(body,18,y+15,1);}}}
  String info=archiveScanning?"Searching saved history... "+String(archiveMatched)+" matches":archiveInfo.length()?archiveInfo:"Latest "+String(archiveSize)+" of "+String(archiveMatched)+" matches; page "+String(archivePage+1);
  if(force||footer!=info){footer=info;lcd.fillRect(12,211,296,27,BG);lcd.setTextColor(TFT_WHITE,BG);lcd.drawString(info.substring(0,49),12,215,1);lcd.drawString(("Find: "+(archiveQuery.length()?archiveQuery:String("all saved messages"))).substring(0,49),12,227,1);}
}
const char* archiveFilterName(){return archiveFilter==1?"Channels":archiveFilter==2?"DMs":archiveFilter==3?"This ch":"All";}
void drawArchive(){screen=Screen::ARCHIVE;header("History");smallButton(154,4,76,26,"Search");smallButton(236,4,72,26,archiveFilterName());smallButton(12,177,68,28,"Prev");smallButton(84,177,68,28,"Next");smallButton(216,177,92,28,"Back");paintArchive(true);}
void startArchive(){stopArchive();archiveSize=0;if(!archiveHits)archiveHits.reset(new(std::nothrow) ArchiveHit[24]);if(!archiveHits){archiveInfo="Low memory; retry after the weather lookup.";archiveMatched=0;drawArchive();return;}archivePage=0;archiveMatched=0;memset(archiveByChannel,0,sizeof(archiveByChannel));archiveInfo="";archiveRadio=activeAddress;archiveFile=storageReady?LittleFS.open(journalPath,"r"):File();if(archiveFile){archiveEnd=archiveFile.size();archiveScanning=true;}else archiveInfo="No saved journal for this radio.";drawArchive();}
void scanArchive(){
  if(!archiveScanning)return;if(activeAddress!=archiveRadio||screen!=Screen::ARCHIVE){stopArchive();return;}
  for(int step=0;step<8&&archiveScanning;step++){
    uint32_t offset=archiveFile.position();if(offset>=archiveEnd){stopArchive();break;}uint8_t b[2]{},data[256];
    if(archiveFile.read(b,2)!=2){archiveInfo="Incomplete saved record; search stopped.";stopArchive();break;}size_t n=b[0]|size_t(b[1])<<8;
    if(!n||n>256||offset+2+n>archiveEnd||archiveFile.read(data,n)!=n){archiveInfo="Incomplete saved record; search stopped.";stopArchive();break;}
    if(n==2&&data[0]==0xf4&&data[1]<40){int ch=data[1];archiveMatched-=archiveByChannel[ch];archiveByChannel[ch]=0;for(int i=0;i<archiveSize;)if(!archiveHits[i].direct&&archiveHits[i].channel==ch){for(int j=i+1;j<archiveSize;j++)archiveHits[j-1]=archiveHits[j];archiveSize--;}else i++;continue;}
    extra::Saved v;if(!extra::saved(data,n,v))continue;
    if((archiveFilter==1&&v.direct)||(archiveFilter==2&&!v.direct)||(archiveFilter==3&&(v.direct||v.channel!=currentChannel)))continue;
    String clean=displayText(packetRawText(data+v.text,n-v.text)),lower=clean,find=archiveQuery;lower.toLowerCase();find.toLowerCase();if(find.length()&&lower.indexOf(find)<0)continue;
    archiveMatched++;if(!v.direct)archiveByChannel[v.channel]++;if(archiveSize==24){for(int j=1;j<24;j++)archiveHits[j-1]=archiveHits[j];archiveSize--;}
    auto& h=archiveHits[archiveSize++];h={};h.offset=offset;h.time=v.time;h.channel=v.channel;h.direct=v.direct;h.outgoing=v.outgoing;clean.toCharArray(h.preview,49);
  }
  if(!archiveScanning||millis()-archivePaintAt>=250){archivePaintAt=millis();paintArchive();}
}
void drawExtraBody(const String& text,int top,int page){
  String body=bubbleBody(text);auto rows=bubbleLines(body);int count=4,lineHeight=pilot_fonts::height(2)+3,height=lineHeight*count;PilotCanvas band(&lcd);band.setColorDepth(16);if(!band.createSprite(296,8)){lcd.setTextColor(TFT_WHITE,BG);wrapped(displayText(text),12,top,6);return;}
  for(int strip=0;strip<height;strip+=8){band.setOrigin(top+strip);band.fillSprite(BG);for(int row=0;row<count;row++){int index=page*count+row;if(index>=int(rows.size()))break;auto& line=rows[index];int x=0,y=row*lineHeight-strip;for(int i=line.start;i<line.end;){char glyph[5];int n=bubbleGlyph(body,i,glyph),unused;uint8_t c=glyph[0];if(n==1&&c>=128)bubbleIcon(band,c-128,x,y,BG);else {band.setTextColor(TFT_WHITE,BG);band.drawString(glyph,x,y,2);}x+=bubbleGlyphWidth(body,i,unused);i+=n;}}lcd.pushCanvas(band,12,top+strip);}band.deleteSprite();
}
void drawArchiveMessage(){screen=Screen::ARCHIVE_MESSAGE;header("Saved message");auto flow=chatFlow(archiveMessage);lcd.setTextColor(ACCENT,BG);lcd.drawString((fieldUtc(archiveMessage.timestamp)+" "+(archiveMessage.direct?String("DM"):String("Channel ")+String(archiveMessage.channel+1))).substring(0,49),12,43,1);lcd.drawString(flow.text.substring(6,flow.userEnd-2).substring(0,49),12,58,1);String body=flow.text.substring(flow.userEnd);auto lines=bubbleLines(bubbleBody(body));archiveTextPage=constrain(archiveTextPage,0,max(0,(int(lines.size())+3)/4-1));drawExtraBody(body,75,archiveTextPage);smallButton(12,177,54,28,"Prev");smallButton(70,177,54,28,"Next");smallButton(128,177,84,28,archiveMessage.direct?"Chat":"Reply");smallButton(216,177,92,28,"Back");lcd.setTextColor(TFT_WHITE,BG);lcd.drawString("Saved history; viewing sends nothing.",12,215,1);}
void openArchiveHit(int index){if(index<0||index>=archiveSize)return;if(archiveScanning)archiveInfo="Search stopped early; Search > Done to rescan.";stopArchive();auto& hit=archiveHits[index];Reply frame{};if(activeAddress!=archiveRadio||(!hit.direct&&hit.offset<journalBoundary[hit.channel])||!readJournalAt(hit.offset,frame)||!savedChat(frame,archiveMessage)){archiveInfo="Record changed; run the search again.";drawArchive();return;}archiveSelected=index;archiveMessageOffset=hit.offset;archiveTextPage=0;drawArchiveMessage();}
void replyArchive(){
  if(!archiveMessage.direct){if(archiveMessageOffset<journalBoundary[archiveMessage.channel]){archiveInfo="Channel changed; search again.";drawArchive();return;}detailMessage=archiveMessage;detailHasMessage=true;replyToChannelMessage();return;}
  if(draft.length()&&(!composingDirect||memcmp(directPeer,archiveMessage.peer,6))){lcd.setTextColor(TFT_ORANGE,BG);lcd.drawString("Finish the current draft first.",12,215,1);return;}
  int found=-1;for(size_t i=0;i<contacts.size();i++)if(contacts[i].type==1&&contacts[i].saved&&!memcmp(contacts[i].key,archiveMessage.peer,6)){if(found>=0){found=-2;break;}found=i;}
  if(found<0){lcd.setTextColor(TFT_ORANGE,BG);lcd.drawString("Load/save a unique matching contact first.",12,215,1);return;}nodeSelected=found;openDirectContact();
}
const char* const helpTitles[]={"Using Mesh Pilot","What a send result means","Check a connection","Find radio coverage","Channel alerts","Bots and weather","Power and saved data","Heltec setup","Repeater management"};
const char* const helpText[]={
 "Chats lists channels and Inbox. Tools has two pages. Hold a message still for 0.7 seconds, then release for details or Reply. Drag down for older messages. Latest returns to the bottom. Quick text fills a draft; Send is always your choice.",
 "Radio accepted means your Heltec accepted the command. Repeat heard means a relayed copy returned. A DM Radio ACK comes from the recipient radio, not the person. Unconfirmed does not prove failure. Check before sending again.",
 "First check Heltec linked. Keep the phone app disconnected. Heard traffic is only receive evidence. Discover nearby asks for a direct two-way reply. A saved contact, Wi-Fi link or silent channel does not prove a mesh path.",
 "Tools > Connection > Discover nearby sends once. Saved repeater > Tools offers Health, Neighbours and Trace. Find path can discover a route. A timeout leaves reach unconfirmed. Coverage stores place tests; Antennas compares A/B/A.",
 "Tools > More > Alerts lets you mark specific channels. New incoming messages wake the screen and leave an alert until Seen. Later keeps it pending. Seen is only local; it sends no acknowledgement. Reading a chat alone does not clear the alert.",
 "Tools > Bots > channel controls each bot. Commands has checkboxes and editable aliases/replies. Replies ignore capital letters. Test and other local commands work offline. Weather needs internet or a labelled cache. Own-radio messages do not trigger the bot.",
 "Use a reliable USB supply and cable. Dimming does not stop reception. Pairing, Wi-Fi, drafts and settings survive app updates. The chat holds 80 recent records; History searches the saved journal. A storage error pauses radio message polling to avoid losing more history.",
 "Tools > More > Heltec reads identity and radio settings. Edit a field then Save. Most values are read back for verification. A Bluetooth PIN cannot be read back. Changing radio parameters can break contact with the mesh; use matching settings.",
 "Choose a saved repeater > Tools > Manage. Enter its guest or admin password on the CYD. Telemetry and access lists need appropriate permissions. The command library prepares text only. Review and Send once. No reply does not prove a change failed."
};
void drawHelp(){screen=Screen::HELP;helpPage=constrain(helpPage,0,8);header(helpTitles[helpPage]);wrapped(helpText[helpPage],12,46,10);smallButton(12,177,68,28,"Prev");smallButton(84,177,68,28,"Next");smallButton(216,177,92,28,"Back");lcd.setTextColor(TFT_WHITE,BG);lcd.drawString((String(helpPage+1)+"/9; available without internet").c_str(),12,215,1);}
bool saveExtraText(){
  if(textPurpose==15){archiveQuery=editText;archiveQuery.trim();return true;}if(textPurpose!=14)return false;
  if(!ensureQuick())return false;char old[121];memcpy(old,quickTexts[quickSelected],121);memset(quickTexts[quickSelected],0,121);editText.toCharArray(quickTexts[quickSelected],121);
  bool ok=fixtureMode||writeQuick(fieldPath(".quick"));quickFailed=!ok;if(!ok){memcpy(quickTexts[quickSelected],old,121);lcd.setTextColor(TFT_ORANGE,BG);lcd.drawString("Not saved; check storage.",85,219,1);}return ok;
}
void returnExtraEditor(){if(editorReturn==Screen::ARCHIVE)startArchive();else drawQuickDetail();}
bool alertTouch(int x,int y);void tickAlerts();bool alertUiSelfTest();bool alertStorageSelfTest();
bool extrasTouch(int x,int y){
  if(alertTouch(x,y))return true;
  if(screen==Screen::QUICK_TEXTS){if(x>=12&&x<=308&&y>=42&&y<170&&(y-42)%32<28){quickSelected=quickPage*4+(y-42)/32;quickInfo="";drawQuickDetail();}else if(y>=177&&y<=205){if(x>=12&&x<=80){quickPage--;drawQuickTexts(quickFromCompose);}else if(x>=84&&x<=152){quickPage++;drawQuickTexts(quickFromCompose);}else if(x>=216&&x<=308){if(quickFromCompose)drawCompose();else drawTools();}}return true;}
  if(screen==Screen::QUICK_DETAIL){if(y>=177&&y<=205){if(x>=12&&x<=104){textPurpose=14;editorReturn=screen;editText=quickTexts[quickSelected];textLimit=120;upperCase=symbols=false;credentialSymbols=0;drawTextEditor();}else if(x>=110&&x<=202){if(!useQuick())drawQuickDetail();}else if(x>=208&&x<=308)drawQuickTexts(quickFromCompose);}return true;}
  if(screen==Screen::ARCHIVE){if(y>=4&&y<=30){if(x>=154&&x<=230){stopArchive();textPurpose=15;editorReturn=screen;editText=archiveQuery;textLimit=24;upperCase=symbols=false;drawTextEditor();}else if(x>=236&&x<=308){archiveFilter=(archiveFilter+1)%4;startArchive();}}else if(x>=12&&x<=308&&y>=43&&y<167&&(y-43)%31<28)openArchiveHit(int(archiveSize)-1-(archivePage*4+(y-43)/31));else if(y>=177&&y<=205){if(x>=12&&x<=80){archivePage--;paintArchive();}else if(x>=84&&x<=152){archivePage++;paintArchive();}else if(x>=216&&x<=308){stopArchive();drawTools();}}return true;}
  if(screen==Screen::ARCHIVE_MESSAGE){if(y>=177&&y<=205){if(x>=12&&x<=66){archiveTextPage--;drawArchiveMessage();}else if(x>=70&&x<=124){archiveTextPage++;drawArchiveMessage();}else if(x>=128&&x<=212)replyArchive();else if(x>=216&&x<=308)drawArchive();}return true;}
  if(screen==Screen::HELP){if(y>=177&&y<=205){if(x>=12&&x<=80){helpPage=max(0,helpPage-1);drawHelp();}else if(x>=84&&x<=152){helpPage=min(8,helpPage+1);drawHelp();}else if(x>=216&&x<=308)drawTools();}return true;}return false;
}
void releaseExtraBuffers(){
  bool quick=screen==Screen::QUICK_TEXTS||screen==Screen::QUICK_DETAIL||(screen==Screen::TEXT_EDIT&&editorReturn==Screen::QUICK_DETAIL);
  bool history=screen==Screen::ARCHIVE||screen==Screen::ARCHIVE_MESSAGE||(screen==Screen::TEXT_EDIT&&editorReturn==Screen::ARCHIVE);
  if(!quick)quickTexts.reset();if(!history&&!archiveScanning){archiveHits.reset();archiveSize=0;archiveMatched=0;}
}
void tickExtras(){scanArchive();tickAlerts();if(!fixtureMode)releaseExtraBuffers();}
bool extrasSelfTest(){
  if(!fixtureMode||client)return false;Screen old=screen;String before=draft;bool from=quickFromCompose;int selected=quickSelected;loadExtras();quickFromCompose=true;quickSelected=0;draft="";bool ok=useQuick()&&draft==quickDefaults[0]&&screen==Screen::COMPOSE;draft=String('x');for(int i=1;i<120;i++)draft+='x';String full=draft;ok=!useQuick()&&draft==full&&ok;quickFromCompose=false;ok=!useQuick()&&draft==full&&ok;
  for(helpPage=0;helpPage<9;helpPage++){drawHelp();ok=ok&&screen==Screen::HELP;}helpPage=0;ok=alertUiSelfTest()&&ok;draft=before;quickFromCompose=from;quickSelected=selected;screen=old;return ok;
}
bool archiveStorageSelfTest(){
  if(archiveScanning||archiveSize)return false;bool wasMuted=lcd.suspended();lcd.suspendOutput(true);String oldPath=journalPath,oldQuery=archiveQuery,oldRadio=archiveRadio,oldInfo=archiveInfo;uint8_t oldFilter=archiveFilter;Screen oldScreen=screen;
  journalPath="/meshpilot-journal-fixture.log";File f=LittleFS.open(journalPath,"w");bool ok=bool(f);
  auto put=[&](const uint8_t* p,size_t n){uint8_t b[2]={uint8_t(n),uint8_t(n>>8)};ok=f.write(b,2)==2&&f.write(p,n)==n&&ok;};
  uint8_t old[]={8,0,0,0,1,0,0,0,'O','l','d'},fresh[]={8,0,0,0,2,0,0,0,'F','r','e','s','h'};
  for(int i=0;i<90;i++)put(old,sizeof(old));uint32_t boundary=f.position();const uint8_t reset[]={0xf4,0};put(reset,2);for(int i=0;i<30;i++)put(fresh,sizeof(fresh));f.close();
  archiveQuery="";archiveFilter=0;startArchive();for(int i=0;archiveScanning&&i<100;i++)scanArchive();ok=ok&&!archiveScanning&&archiveSize==24&&archiveMatched==30;for(int i=0;i<archiveSize;i++)ok=ok&&archiveHits[i].offset>boundary;
  archiveQuery="fReSh";startArchive();for(int i=0;archiveScanning&&i<100;i++)scanArchive();ok=ok&&archiveSize==24;
  archiveFilter=2;startArchive();for(int i=0;archiveScanning&&i<100;i++)scanArchive();ok=ok&&archiveSize==0;
  f=LittleFS.open(journalPath,"a");uint8_t bad[]={1,1};f.write(bad,2);f.close();archiveFilter=0;startArchive();for(int i=0;archiveScanning&&i<100;i++)scanArchive();ok=ok&&!archiveScanning&&archiveInfo.length()>0;
  stopArchive();LittleFS.remove(journalPath);journalPath=oldPath;archiveQuery=oldQuery;archiveRadio=oldRadio;archiveInfo=oldInfo;archiveFilter=oldFilter;archiveSize=0;archiveMatched=0;archivePage=0;screen=oldScreen;lcd.suspendOutput(wasMuted);return ok;
}
bool extrasStorageSelfTest(){
  if(!ensureQuick())return false;
  if(!storageReady||archiveScanning||archiveSize||weatherBusyForDiagnostics())return false;char saved[8][121];memcpy(saved,quickTexts.get(),sizeof(saved));String oldPath=journalPath;journalPath="/meshpilot-offline-fixture.log";
  for(int i=0;i<8;i++){memset(quickTexts[i],0,121);memset(quickTexts[i],'A'+i,120);}bool ok=writeQuick(fieldPath(".quick"));memset(quickTexts.get(),0,8*121);ok=readQuick(fieldPath(".quick"),quickTexts.get())&&ok;for(int i=0;i<8;i++)ok=quickTexts[i][119]=='A'+i&&ok;
  File f=LittleFS.open(fieldPath(".quick"),"r+");if(f){f.seek(9);f.write(uint8_t(0));f.close();}else ok=false;ok=!readQuick(fieldPath(".quick"),quickTexts.get())&&ok;LittleFS.remove(fieldPath(".quick"));memcpy(quickTexts.get(),saved,sizeof(saved));journalPath=oldPath;return alertStorageSelfTest()&&archiveStorageSelfTest()&&ok;
}
