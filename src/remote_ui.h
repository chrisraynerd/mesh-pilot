#pragma once
remote_tools::Health remoteHealth;
remote_tools::Neighbours remoteNeighbours;
remote_tools::Trace remoteTrace;
uint8_t healthKey[32]{},neighboursKey[32]{},traceKey[32]{},traceRoute[64]{};
bool haveRemoteHealth=false,haveRemoteNeighbours=false,haveRemoteTrace=false;
uint32_t healthAt=0,healthRtt=0,neighboursAt=0,traceAt=0,advancedTag=0,traceNonce=0;
uint8_t traceLength=0,traceFlags=0;
uint16_t neighbourOffset=0,requestedNeighbourOffset=0;
int healthPage=0,tracePage=0;
NetworkAction advancedAction=NetworkAction::NONE;
String remoteInfo;
bool remoteNode(){return nodeSelected>=0&&nodeSelected<int(contacts.size())&&contacts[nodeSelected].type==2;}
String remoteName(){return remoteNode()?displayText(String(contacts[nodeSelected].name)):String("Unknown repeater");}
bool remoteOwned(const uint8_t* key){return remoteNode()&&!memcmp(contacts[nodeSelected].key,key,32);}
void remoteFooter(const String& text){lcd.setTextColor(TFT_WHITE,BG);lcd.drawString(text.substring(0,49),12,215,1);}
void drawRemoteMenu(){
  if(!remoteNode()){drawNodes();return;}screen=Screen::REPEATER_TOOLS;header("Repeater tools");
  smallButton(12,42,296,30,"Health report");smallButton(12,78,296,30,"Neighbours");smallButton(12,114,296,30,"Trace saved route");smallButton(12,150,296,30,"Manage / login / console");
  lcd.setTextColor(TFT_WHITE,BG);smallButton(12,190,100,28,"Back");lcd.drawString("Opening a tool does not transmit.",12,225,1);
}
String remoteSignal(int value){return value<0&&value>=-200?String(value)+" dBm":String("not reported");}
void drawRemoteHealth(){
  if(!remoteNode()){drawNodes();return;}screen=Screen::REPEATER_HEALTH;header(("Repeater health "+String(healthPage+1)+"/3").c_str());lcd.setTextColor(TFT_WHITE,BG);lcd.drawString(remoteName().substring(0,40),12,43,2);
  if(haveRemoteHealth&&remoteOwned(healthKey)){
    auto& h=remoteHealth;String rows[6];
    if(healthPage==0){rows[0]=h.battery?"Battery: "+String(h.battery/1000.0f,2)+" V":"Battery: not reported";rows[1]="Uptime: "+String(h.uptime/86400)+"d "+String((h.uptime%86400)/3600)+"h "+String((h.uptime%3600)/60)+"m";rows[2]="Transmit queue: "+String(h.queue);rows[3]="Noise floor: "+remoteSignal(h.noise);rows[4]="Last RSSI: "+remoteSignal(h.rssi);rows[5]=(h.groups&2)?"Last SNR: "+String(h.snr/4.0f,2)+" dB":"Last SNR: not reported";}
    else if(healthPage==1){rows[0]="Packets RX / TX: "+String(h.rx)+" / "+String(h.tx);rows[1]="TX airtime: "+String(h.txAir)+"s";rows[2]=(h.groups&8)?"RX airtime: "+String(h.rxAir)+"s":"RX airtime: not reported";rows[3]=(h.groups&1)?"Flood RX / TX: "+String(h.floodRx)+" / "+String(h.floodTx):"Flood counts: not reported";rows[4]=(h.groups&1)?"Direct RX / TX: "+String(h.directRx)+" / "+String(h.directTx):"Direct counts: not reported";rows[5]="Counters since the repeater restarted.";}
    else {rows[0]=(h.groups&2)?"Error flags: 0x"+String(h.errors,HEX):"Error flags: not reported";rows[1]=(h.groups&4)?"Duplicate flood / direct: "+String(h.floodDups)+" / "+String(h.directDups):"Duplicate counts: not reported";rows[2]=(h.groups&16)?"Receive errors: "+String(h.rxErrors):"Receive errors: not reported";rows[3]="Reply received "+fieldAge(healthAt);rows[4]="Round trip: "+String(healthRtt/1000.0f,1)+"s";rows[5]="Signal values are readings at the repeater.";}
    for(int i=0;i<6;i++)lcd.drawString(rows[i].substring(0,49),12,70+i*16,1);
  }else wrapped("No decoded report for this repeater yet. Refresh sends one status request. Firmware or permissions may prevent a reply.",12,73,6);
  smallButton(12,177,56,28,"Prev");smallButton(72,177,56,28,"Next");smallButton(132,177,80,28,"Refresh");smallButton(216,177,92,28,"Back");
  remoteFooter(remoteWaiting?networkResult:remoteInfo.length()?remoteInfo:"Historical readings; refresh for a new observation.");
}
String neighbourName(const uint8_t* prefix){
  const diagnostics::Contact* found=nullptr;int count=0;for(const auto& c:contacts)if(!memcmp(c.key,prefix,8)){found=&c;count++;}
  return count==1?displayText(String(found->name)):String(count?"Ambiguous ":"ID ")+hexText(prefix,8);
}
void drawRemoteNeighbours(){
  if(!remoteNode()){drawNodes();return;}screen=Screen::REPEATER_NEIGHBOURS;header("Repeater neighbours");
  if(haveRemoteNeighbours&&remoteOwned(neighboursKey)){
    for(int i=0;i<remoteNeighbours.count;i++){auto& v=remoteNeighbours.rows[i];int y=43+i*31;lcd.fillRoundRect(12,y,296,28,4,PANEL);lcd.setTextColor(ACCENT,PANEL);lcd.drawString(neighbourName(v.key).substring(0,35),19,y+2,1);lcd.setTextColor(TFT_WHITE,PANEL);lcd.drawString("Heard "+String(v.age)+"s before reply; SNR "+String(v.snr/4.0f,1)+" dB",19,y+15,1);}
    if(!remoteNeighbours.count){lcd.setTextColor(TFT_WHITE,BG);lcd.drawString("The repeater returned an empty list.",12,67,1);}
  }else wrapped("Load requests up to four neighbours heard by this repeater. It does not list every reachable mesh node. Firmware or permissions may restrict replies.",12,50,7);
  smallButton(12,177,56,28,"Prev");smallButton(72,177,56,28,"Next");smallButton(132,177,80,28,"Load");smallButton(216,177,92,28,"Back");
  String info=haveRemoteNeighbours&&remoteOwned(neighboursKey)?"Offset "+String(neighbourOffset)+" / "+String(remoteNeighbours.total)+"; snapshot "+fieldAge(neighboursAt):remoteInfo;
  remoteFooter(remoteWaiting?networkResult:info);
}
void drawRemoteTrace(){
  if(!remoteNode()){drawNodes();return;}screen=Screen::REPEATER_TRACE;header("Trace saved route");
  if(haveRemoteTrace&&remoteOwned(traceKey)){
    int total=remoteTrace.count+1;tracePage=constrain(tracePage,0,(total-1)/5);
    for(int row=0;row<5;row++){int i=tracePage*5+row;if(i>=total)break;String label=i==remoteTrace.count?"Heltec (final link)":String(i+1)+": "+hexText(remoteTrace.hashes+i*remoteTrace.width,remoteTrace.width);
      int snr=i==remoteTrace.count?remoteTrace.finalSnr:remoteTrace.snr[i];lcd.setTextColor(ACCENT,BG);lcd.drawString(label,12,48+row*23,1);lcd.setTextColor(TFT_WHITE,BG);lcd.drawString(String(snr/4.0f,2)+" dB",231,48+row*23,1);}
  }else wrapped("Run sends one trace through the saved outbound repeaters, selected repeater and reverse route. Find path first if no route is saved. Three-byte paths are not supported by the trace protocol.",12,48,8);
  smallButton(12,177,56,28,"Prev");smallButton(72,177,56,28,"Next");smallButton(132,177,80,28,"Run");smallButton(216,177,92,28,"Back");remoteFooter(remoteWaiting?networkResult:remoteInfo.length()?remoteInfo:"Path hashes can collide; SNR is per received link.");
}
void refreshRemoteTools(){if(screen==Screen::REPEATER_HEALTH)drawRemoteHealth();else if(screen==Screen::REPEATER_NEIGHBOURS)drawRemoteNeighbours();else if(screen==Screen::REPEATER_TRACE)drawRemoteTrace();}
bool remoteToolActive(){return advancedAction!=NetworkAction::NONE;}
void resetRemoteMode(){advancedAction=NetworkAction::NONE;advancedTag=0;}
void resetRemoteSession(){resetRemoteMode();haveRemoteHealth=haveRemoteNeighbours=haveRemoteTrace=false;remoteInfo="";neighbourOffset=0;healthPage=tracePage=0;}
void recordRemoteHealth(const Reply& r){
  bool repeater=false;for(const auto& c:contacts)if(c.type==2&&!memcmp(c.key,remoteKey,32))repeater=true;if(!repeater)return;
  remote_tools::Health h;if(remote_tools::health(r.data+8,r.length-8,h)){remoteHealth=h;haveRemoteHealth=true;memcpy(healthKey,remoteKey,32);healthAt=millis();healthRtt=millis()-remoteStarted;remoteInfo="Report decoded; values belong to the repeater.";}
  else remoteInfo="Reply confirmed; this status format is not decoded.";
}
void requestRemoteTool(NetworkAction action,int offset=0){
  if(!remoteNode())return;
  if(!ready||!linkActive||contactsParked||!contacts[nodeSelected].saved){remoteInfo="Connect and save this repeater first.";refreshRemoteTools();return;}
  if(networkBusy()){remoteInfo="A radio check is already running.";refreshRemoteTools();return;}
  if(action==NetworkAction::STATUS){remoteInfo="";requestProbe(false);return;}
  if(action==NetworkAction::TRACE){auto& c=contacts[nodeSelected];if(c.routeStale){remoteInfo="Route changed; reload contacts first.";refreshRemoteTools();return;}
    traceLength=remote_tools::tracePath(c.path,c.route,c.key,traceRoute,traceFlags);if(!traceLength){remoteInfo="Find a short 1/2-byte saved path first.";refreshRemoteTools();return;}
    traceNonce=esp_random();advancedTag=esp_random()|1u;
  }else {requestedNeighbourOffset=constrain(offset,0,65535);advancedTag=0;}
  memcpy(remoteKey,contacts[nodeSelected].key,32);haveProbeTarget=true;advancedAction=action;networkAction=action;networkResult="Preparing one request...";remoteInfo="";refreshRemoteTools();
}
bool dispatchRemoteTool(NetworkAction action){
  if(action!=NetworkAction::NEIGHBOURS&&action!=NetworkAction::TRACE)return false;
  uint8_t q[75]{};size_t len=0;
  if(action==NetworkAction::TRACE){q[0]=0x24;protocol::write32(q+1,advancedTag);protocol::write32(q+5,traceNonce);q[9]=traceFlags;memcpy(q+10,traceRoute,traceLength);len=10+traceLength;}
  else {q[0]=0x32;memcpy(q+1,remoteKey,32);q[33]=6;q[34]=0;q[35]=4;q[36]=uint8_t(requestedNeighbourOffset);q[37]=uint8_t(requestedNeighbourOffset>>8);q[38]=0;q[39]=8;protocol::write32(q+40,esp_random());len=44;}
  remoteWaiting=true;remoteStarted=millis();remoteDeadline=millis()+60000;networkResult="Requesting transmission; waiting for a reply.";
  if(!sendCommand(q,len,Pending::PROBE)){remoteWaiting=false;networkResult=remoteInfo="Request write failed; no automatic retry.";advancedAction=NetworkAction::NONE;}refreshRemoteTools();return true;
}
bool handleRemoteToolReply(const Reply& r){
  if(advancedAction==NetworkAction::NONE)return false;
  if(pending==Pending::PROBE&&r.code==1){pending=Pending::NONE;remoteWaiting=false;advancedAction=NetworkAction::NONE;networkResult=remoteInfo="Radio rejected this request; no reply confirmed.";refreshRemoteTools();return true;}
  if(pending==Pending::PROBE&&r.code==6&&r.length>=10){pending=Pending::NONE;if(advancedAction==NetworkAction::NEIGHBOURS)advancedTag=protocol::read32(r.data+2);
    if(remoteWaiting){remoteDeadline=millis()+constrain(min(protocol::read32(r.data+6),uint32_t(115000))+5000,uint32_t(15000),uint32_t(120000));networkResult="Radio accepted; waiting for the remote reply.";}refreshRemoteTools();return true;}
  if(!remoteWaiting)return false;bool matched=false;
  if(advancedAction==NetworkAction::NEIGHBOURS&&advancedTag&&remote_tools::neighbours(r.data,r.length,advancedTag,remoteNeighbours)){haveRemoteNeighbours=true;memcpy(neighboursKey,remoteKey,32);neighbourOffset=requestedNeighbourOffset;neighboursAt=millis();remoteInfo="Neighbour snapshot received.";matched=true;}
  if(advancedAction==NetworkAction::TRACE&&remote_tools::trace(r.data,r.length,advancedTag,traceNonce,traceRoute,traceLength,remoteTrace)){haveRemoteTrace=true;memcpy(traceKey,remoteKey,32);traceAt=millis();tracePage=0;remoteInfo="Trace reply received; short IDs are not identities.";matched=true;}
  if(matched){networkResult=remoteInfo;remoteWaiting=false;advancedAction=NetworkAction::NONE;noteFieldProof(2,"Selected repeater");refreshRemoteTools();return true;}return false;
}
void tickRemoteTools(){
  if(advancedAction!=NetworkAction::NONE&&networkAction==NetworkAction::NONE&&!remoteWaiting){advancedAction=NetworkAction::NONE;remoteInfo=networkResult;refreshRemoteTools();}
}
bool remoteToolsTouch(int x,int y){
  if(screen==Screen::REPEATER_TOOLS){if(x>=12&&x<=308){if(y>=42&&y<=72){healthPage=0;drawRemoteHealth();}else if(y>=78&&y<=108){neighbourOffset=0;drawRemoteNeighbours();}else if(y>=114&&y<=144){tracePage=0;drawRemoteTrace();}else if(y>=150&&y<=180)openAdmin();else if(x<=112&&y>=190&&y<=218)drawNode();}return true;}
  if(screen!=Screen::REPEATER_HEALTH&&screen!=Screen::REPEATER_NEIGHBOURS&&screen!=Screen::REPEATER_TRACE)return false;
  if(y>=177&&y<=205){if(x>=216&&x<=308){drawRemoteMenu();return true;}
    if(screen==Screen::REPEATER_HEALTH){if(x>=12&&x<=68){healthPage=(healthPage+2)%3;drawRemoteHealth();}else if(x>=72&&x<=128){healthPage=(healthPage+1)%3;drawRemoteHealth();}else if(x>=132&&x<=212)requestRemoteTool(NetworkAction::STATUS);}
    else if(screen==Screen::REPEATER_NEIGHBOURS){if(x>=12&&x<=68)requestRemoteTool(NetworkAction::NEIGHBOURS,max(0,int(neighbourOffset)-4));else if(x>=72&&x<=128){if(haveRemoteNeighbours&&remoteOwned(neighboursKey)&&neighbourOffset+remoteNeighbours.count<remoteNeighbours.total)requestRemoteTool(NetworkAction::NEIGHBOURS,neighbourOffset+4);}else if(x>=132&&x<=212)requestRemoteTool(NetworkAction::NEIGHBOURS,neighbourOffset);}
    else {if(x>=12&&x<=68){tracePage--;drawRemoteTrace();}else if(x>=72&&x<=128){tracePage++;drawRemoteTrace();}else if(x>=132&&x<=212)requestRemoteTool(NetworkAction::TRACE);}
  }return true;
}

bool remoteUiSelfTest(){
  if(!fixtureMode||client||!lcd.suspended()||!contacts.empty())return false;
  Screen oldScreen=screen;int oldSelected=nodeSelected;Pending oldPending=pending;
  diagnostics::Contact node{};node.type=2;node.saved=true;strcpy(node.name,"Fixture repeater");contacts.push_back(node);nodeSelected=0;
  drawRemoteMenu();bool ok=screen==Screen::REPEATER_TOOLS&&pending==oldPending;
  for(healthPage=0;healthPage<3;healthPage++){haveRemoteHealth=true;drawRemoteHealth();ok=ok&&screen==Screen::REPEATER_HEALTH&&pending==oldPending;}
  haveRemoteNeighbours=true;remoteNeighbours.count=1;drawRemoteNeighbours();ok=ok&&screen==Screen::REPEATER_NEIGHBOURS&&pending==oldPending;
  haveRemoteTrace=true;remoteTrace.count=1;remoteTrace.width=1;drawRemoteTrace();ok=ok&&screen==Screen::REPEATER_TRACE&&pending==oldPending;
  haveRemoteHealth=haveRemoteNeighbours=haveRemoteTrace=false;remoteHealth={};remoteNeighbours={};remoteTrace={};healthPage=tracePage=0;
  contacts.clear();nodeSelected=oldSelected;screen=oldScreen;return ok;
}
