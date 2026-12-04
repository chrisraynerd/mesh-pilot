constexpr int CHAT_X=12,CHAT_Y=41,CHAT_WIDTH=296,CHAT_HEIGHT=144;
constexpr int CHAT_BUTTON_Y=189,CHAT_BUTTON_HEIGHT=21,CHAT_BUTTON_WIDTH=92,CHAT_BUTTON_STEP=102;
constexpr uint8_t CHAT_FONT=3;
const int CHAT_LINE=pilot_fonts::height(CHAT_FONT)+3,CHAT_BODY=20,CHAT_GAP=5;
struct BubbleLine {int start,end,width;};
struct TimelineBubble {uint64_t id;int message,top,height,x,width;String sender,body,time;std::vector<BubbleLine> lines;};
std::vector<TimelineBubble> timelineBubbles;
scroll_tools::Position chatPosition;
String timelineKey;
PilotCanvas chatCanvas(&lcd);
bool chatCanvasReady=false,chatCanvasAttempted=false;
int chatBandHeight=8;
bool chatGesture=false,chatMoved=false;
int chatSamples[3]={},chatSample=0,chatLastY=0,chatStartY=0;
uint32_t chatLastDown=0,chatLastPaint=0;
uint64_t chatTapId=0;
scroll_tools::DetailHold chatDetailHold;

bool messageScreen(){return screen==Screen::CHAT||screen==Screen::DIRECT_CHAT||screen==Screen::INBOX;}
void releaseChatCanvas(){if(chatCanvasReady){chatCanvas.deleteSprite();chatCanvasReady=false;}chatCanvasAttempted=false;chatGesture=false;}
void chatButton(int column,const char* label){
  int x=CHAT_X+column*CHAT_BUTTON_STEP;lcd.fillRoundRect(x,CHAT_BUTTON_Y,CHAT_BUTTON_WIDTH,CHAT_BUTTON_HEIGHT,3,PANEL);lcd.setTextColor(ACCENT,PANEL);
  lcd.drawCentreString(label,x+CHAT_BUTTON_WIDTH/2,CHAT_BUTTON_Y+(CHAT_BUTTON_HEIGHT-pilot_fonts::height(1))/2,1);
}
int chatButtonAt(int x,int y){
  if(y<CHAT_BUTTON_Y-2||y>CHAT_BUTTON_Y+CHAT_BUTTON_HEIGHT+2)return -1;
  for(int column=0;column<3;column++){int left=CHAT_X+column*CHAT_BUTTON_STEP;if(x>=left-2&&x<=left+CHAT_BUTTON_WIDTH+2)return column;}return -1;
}
void chatButtons(){
  static uint32_t drawnAt=0;static Screen lastScreen=Screen::HOME;static bool lastNew=false;
  bool force=drawnAt!=lcd.clears()||lastScreen!=screen;
  if(force||lastNew!=chatPosition.newMessages)chatButton(0,chatPosition.newMessages?"New messages":"Latest");
  if(force){chatButton(1,screen==Screen::INBOX?"Channels":"Write");chatButton(2,"Back");}
  drawnAt=lcd.clears();lastScreen=screen;lastNew=chatPosition.newMessages;
}
String bubbleBody(String body){
  for(size_t i=0;i<sizeof(text_render::iconLabels)/sizeof(text_render::iconLabels[0]);i++){char marker[2]={char(128+i),0};body.replace(text_render::iconLabels[i],marker);}return body;
}
// Internal icon markers occupy continuation-byte values only at glyph boundaries.
// Consume a complete UTF-8 sequence before interpreting the next marker.
int bubbleGlyph(const String& text,int at,char (&glyph)[5]){
  size_t end=at;uint8_t c=text[at];if(c>=0xc2)text_render::next(reinterpret_cast<const uint8_t*>(text.c_str()),text.length(),end);else end++;
  int n=min(4,int(end)-at);memcpy(glyph,text.c_str()+at,n);glyph[n]=0;return n;
}
int bubbleGlyphWidth(const String& text,int at,int& count,uint8_t font=2){char glyph[5];count=bubbleGlyph(text,at,glyph);return count==1&&uint8_t(glyph[0])>=128?18:lcd.textWidth(glyph,font);}
std::vector<BubbleLine> bubbleLines(const String& text,uint8_t font=2){
  std::vector<BubbleLine> rows;int start=0,length=text.length();
  while(start<length){int end=start,width=0,space=-1,spaceWidth=0;
    while(end<length&&text[end]!='\n'){int count=0,next=bubbleGlyphWidth(text,end,count,font);if(width+next>244)break;if(text[end]==' '){space=end;spaceWidth=width;}width+=next;end+=count;}
    bool newline=end<length&&text[end]=='\n';if(!newline&&end<length&&space>start){end=space;width=spaceWidth;}
    if(end==start&&!newline){int count=0;width=bubbleGlyphWidth(text,start,count,font);end+=count;}
    rows.push_back({start,end,width});start=end;if(start<length&&text[start]=='\n')start++;while(start<length&&text[start]==' ')start++;
  }if(rows.empty())rows.push_back({0,0,0});return rows;
}

void bubbleIcon(PilotCanvas& t,uint8_t icon,int x,int y,uint16_t background){
  const uint16_t yellow=0xFEA0,red=0xF986;int cx=x+8,cy=y+8;
  if(icon==28){
    t.fillCircle(cx,cy,7,yellow);t.fillCircle(x+5,y+5,2,background);t.fillCircle(x+11,y+5,2,background);t.fillRoundRect(x+6,y+9,5,6,2,background);
    t.fillRoundRect(x,y+8,3,8,1,0xFD8E);t.fillRoundRect(x+14,y+8,3,8,1,0xFD8E);
  }
  else if(icon==29){t.fillRoundRect(x+5,y+1,10,9,2,yellow);t.fillRoundRect(x+7,y+7,4,9,2,yellow);t.fillRect(x+1,y+1,3,8,0x5C7F);}
  else if(icon==33){t.fillTriangle(x+7,y+1,x+2,y+12,x+7,y+12,yellow);t.fillTriangle(x+9,y+1,x+9,y+12,x+14,y+12,yellow);t.fillRect(x+1,y+12,6,4,ACCENT);t.fillRect(x+9,y+12,6,4,ACCENT);}
  else if(icon==34){t.fillRoundRect(x+3,y+4,9,12,2,yellow);t.fillCircle(x+5,y+4,3,TFT_WHITE);t.fillCircle(x+10,y+4,3,TFT_WHITE);t.drawLine(x+12,y+7,x+15,y+7,yellow);t.drawLine(x+15,y+7,x+15,y+13,yellow);t.drawLine(x+12,y+13,x+15,y+13,yellow);}
  else if(icon==35){t.fillTriangle(x+3,y+11,x+12,y+2,x+15,y+5,TFT_WHITE);t.fillTriangle(x+3,y+11,x+7,y+15,x+15,y+5,TFT_WHITE);t.fillCircle(x+11,y+6,2,ACCENT);t.fillTriangle(x+2,y+11,x,y+17,x+7,y+15,red);}
  else if(icon==38){for(int a=0;a<2;a++){t.fillRoundRect(x+2+a*6,y+6,6,9,2,yellow);for(int i=0;i<3;i++)t.drawLine(x+2+a*6+i*2,y+7,x+a*6+i*2,y+2,yellow);}t.drawLine(x+10,y,x+10,y+3,ACCENT);t.drawLine(x+14,y+2,x+12,y+4,ACCENT);}
  else if(icon==39){t.fillCircle(x+7,y+10,5,yellow);t.fillCircle(x+7,y+10,2,background);for(int i=0;i<3;i++)t.fillRoundRect(x+9+i*2,y+1+i,2,10,1,yellow);}
  else if(icon==40){t.fillRoundRect(x+2,y+10,13,6,3,yellow);t.fillRoundRect(x+10,y+3,5,12,2,yellow);t.fillRoundRect(x+6,y+1,8,5,2,yellow);t.fillCircle(x+8,y+11,4,yellow);}
  else if(icon==42){t.fillTriangle(x+1,y+16,x+5,y+5,x+12,y+12,yellow);t.fillCircle(x+12,y+3,1,red);t.fillCircle(x+15,y+8,1,ACCENT);t.drawLine(x+3,y+2,x+5,y+3,ACCENT);t.drawLine(x+9,y,x+9,y+2,TFT_GREEN);}
  else if(icon==15){t.drawLine(x+3,y+3,x+13,y+13,red);t.drawLine(x+3,y+13,x+13,y+3,red);}
  else if(icon==16){t.setTextColor(yellow,background);t.drawString("?",x+3,y,2);}
  else if(icon==17){t.fillTriangle(x,y+8,x+8,y,x+16,y+8,red);t.fillRect(x+3,y+7,10,9,0xAD55);t.fillRect(x+7,y+10,3,6,background);}
  else if(icon==18){t.fillCircle(cx,y+5,5,red);t.fillTriangle(x+3,y+6,x+13,y+6,cx,y+16,red);t.fillCircle(cx,y+5,2,background);}
  else if(icon==19){t.fillCircle(cx,cy,4,yellow);for(int d=-7;d<=7;d+=14){t.drawLine(cx+d,cy,cx+d/2,cy,yellow);t.drawLine(cx,cy+d,cx,cy+d/2,yellow);}}
  else if(icon==20||icon==21){t.fillCircle(x+5,y+7,4,0xCE79);t.fillCircle(x+10,y+5,5,0xCE79);t.fillRoundRect(x+1,y+7,15,6,3,0xCE79);if(icon==21)for(int i=0;i<3;i++)t.drawLine(x+4+i*4,y+13,x+2+i*4,y+16,ACCENT);}
  else if(icon==22){t.fillTriangle(x+9,y,x+2,y+9,x+9,y+9,yellow);t.fillTriangle(x+7,y+6,x+14,y+6,x+6,y+17,yellow);}
  else if(icon==23){t.fillTriangle(x+8,y,x+1,y+13,x+15,y+13,red);t.fillCircle(cx,y+11,5,red);t.fillTriangle(x+8,y+5,x+5,y+15,x+12,y+15,yellow);}
  else if(icon==24||icon==25){t.fillRoundRect(x+3,y+2,11,14,2,0xAD55);t.fillRect(x+5,y+4,7,7,background);if(icon==25){t.drawLine(x+5,y+3,x+3,y,0xAD55);for(int i=0;i<3;i++)t.drawFastHLine(x+5,y+12+i,6,background);}else t.fillCircle(cx,y+14,1,background);}
  else if(icon==26){t.fillRoundRect(x+3,y+6,11,9,3,red);t.fillRect(x+1,y+15,15,2,0xAD55);t.drawLine(cx,y,cx,y+3,yellow);t.drawLine(x,y+3,x+3,y+5,yellow);t.drawLine(x+16,y+3,x+13,y+5,yellow);}
  else if(icon==1){t.fillCircle(x+5,y+5,4,red);t.fillCircle(x+11,y+5,4,red);t.fillTriangle(x+1,y+6,x+15,y+6,x+8,y+15,red);}
  else if(icon==3){t.drawLine(x+2,y+8,x+6,y+12,TFT_GREEN);t.drawLine(x+6,y+12,x+14,y+3,TFT_GREEN);t.drawLine(x+2,y+9,x+6,y+13,TFT_GREEN);t.drawLine(x+6,y+13,x+14,y+4,TFT_GREEN);}
  else if(icon==4||icon==27){t.fillTriangle(x+8,y,x,y+15,x+16,y+15,yellow);t.fillRect(x+7,y+5,2,6,background);t.fillRect(x+7,y+12,2,2,background);}
  else if(icon==5){t.fillRoundRect(x,y+1,17,14,2,red);t.setTextColor(TFT_WHITE,red);t.drawString("SOS",x,y+4,1);}
  else if(icon==2){t.fillRoundRect(x+5,y+6,10,9,2,yellow);t.fillRoundRect(x+7,y+1,4,9,2,yellow);t.fillRect(x+1,y+7,3,8,0x5C7F);}
  else if(icon==6||icon==7){t.fillRoundRect(x+4,y+7,10,9,3,yellow);for(int i=0;i<4;i++)t.fillRoundRect(x+3+i*3,y+1+(i%3==0?2:0),2,10,1,yellow);t.drawLine(x+1,y+8,x+5,y+13,yellow);}
  else {if(icon==8){t.fillTriangle(x+1,y,x+2,y+9,x+7,y+5,yellow);t.fillTriangle(x+15,y,x+14,y+9,x+9,y+5,yellow);}
    t.fillCircle(cx,cy,7,yellow);t.fillCircle(x+5,y+6,1,background);t.fillCircle(x+11,y+6,1,background);
    if(icon==10||icon==11||icon==14){t.drawLine(x+4,y+12,x+7,y+10,background);t.drawLine(x+7,y+10,x+12,y+12,background);}
    else {t.drawLine(x+4,y+10,x+6,y+12,background);t.drawLine(x+6,y+12,x+10,y+12,background);t.drawLine(x+10,y+12,x+12,y+10,background);}
    if(icon==11)t.fillCircle(x+13,y+10,2,ACCENT);
    if(icon==12)t.drawLine(x+9,y+6,x+13,y+6,background);
    if(icon==13){t.fillRect(x+2,y+4,6,4,background);t.fillRect(x+9,y+4,6,4,background);t.drawLine(x+6,y+5,x+10,y+5,background);}
    if(icon==14){t.drawLine(x+3,y+3,x+7,y+5,background);t.drawLine(x+9,y+5,x+13,y+3,background);}
    if(icon==30){t.drawLine(x+4,y+4,x+7,y+4,background);t.fillCircle(x+11,y+13,3,0xFD8E);t.drawLine(x+6,y+10,x+10,y+10,background);}
    if(icon==31){t.fillCircle(x+5,y+5,2,TFT_WHITE);t.fillCircle(x+11,y+5,2,TFT_WHITE);t.drawFastHLine(x+5,y+11,7,background);}
    if(icon==32)t.fillCircle(cx,y+11,3,background);
    if(icon==36){t.fillCircle(x+14,y+10,2,red);t.fillCircle(x+16,y+10,2,red);t.fillTriangle(x+12,y+10,x+18,y+10,x+15,y+15,red);}
    if(icon==37)t.fillRoundRect(x+7,y+11,4,5,2,red);
    if(icon==41){t.drawFastHLine(x+3,y+6,4,background);t.drawFastHLine(x+9,y+6,4,background);t.setTextColor(TFT_WHITE,background);t.drawString("z",x+12,y-2,1);}
    if(icon==9){t.fillCircle(x+1,y+9,2,0x5C7F);t.fillCircle(x+15,y+9,2,0x5C7F);}}
}
String bubbleStatus(const ChatMessage& m){
  if(!m.outgoing)return "";
  for(const auto& result:sendResults)if(result.timestamp==m.timestamp){switch(result.state){
    case field::SendState::ACK:return "Radio ACK";case field::SendState::REPEAT:return "Repeated";
    case field::SendState::REQUESTING:return "Sending";case field::SendState::ACCEPTED:return "Accepted";
    case field::SendState::REJECTED:return "Rejected";default:return "Unconfirmed";}}
  return "Unconfirmed";
}
void drawBubble(PilotCanvas& target,const TimelineBubble& b,int y){
  bool outgoing=messages[b.message].outgoing;uint16_t background=outgoing?uint16_t(0x124B):uint16_t(0x2968);
  target.fillRoundRect(b.x,y,b.width,b.height-CHAT_GAP,6,background);
  target.setTextSize(1);target.setTextColor(outgoing?uint16_t(0x8FFB):uint16_t(0xFD8E),background);target.drawString(b.sender,b.x+9,y+4,1);
  int quoteEnd=b.body.startsWith("> ")?b.body.indexOf('\n'):-1;if(quoteEnd<4||quoteEnd>=48)quoteEnd=-1;
  for(size_t line=0;line<b.lines.size();line++){int yy=y+CHAT_BODY+int(line)*CHAT_LINE;if(yy+pilot_fonts::height(CHAT_FONT)<=0||yy>=target.height())continue;
    auto& row=b.lines[line];int x=b.x+9;bool quoted=row.start<quoteEnd;
    if(quoted)target.drawFastVLine(b.x+5,yy,17,ACCENT);
    for(int i=row.start;i<row.end;){char glyph[5];int count=bubbleGlyph(b.body,i,glyph);uint8_t c=glyph[0];if(count==1&&c>=128)bubbleIcon(target,c-128,x,yy,background);
      else {target.setTextColor(quoted?uint16_t(0xA65F):TFT_WHITE,background);target.drawString(glyph,x,yy,CHAT_FONT);}int unused;x+=bubbleGlyphWidth(b.body,i,unused,CHAT_FONT);i+=count;}}
  String meta=b.time,delivery=bubbleStatus(messages[b.message]);if(delivery.length())meta+="  "+delivery;
  target.setTextColor(0x5C7F,background);target.drawString(meta,b.x+b.width-9-lcd.textWidth(meta,1),y+4,1);
}
void paintTimeline(){
  if(!chatCanvasAttempted){chatCanvasAttempted=true;chatCanvas.setColorDepth(16);
    for(chatBandHeight=8;chatBandHeight>=1;chatBandHeight/=2)if(chatCanvas.createSprite(CHAT_WIDTH,chatBandHeight)){chatCanvasReady=true;break;}
    Serial.printf("Chat bubbles: %s; band rows %d; free heap %u\n",chatCanvasReady?"buffered strips":"unavailable",chatBandHeight,ESP.getFreeHeap());}
  int padding=max(0,CHAT_HEIGHT-chatPosition.height);lcd.setTextSize(1);
  for(const auto& b:timelineBubbles){int y=padding+b.top-chatPosition.offset;if(y<CHAT_HEIGHT&&y+b.height-CHAT_GAP>0)noteRead(messages[b.message]);}
  if(chatCanvasReady){chatCanvas.setTextSize(1);chatCanvas.setTextDatum(TL_DATUM);
    for(int top=0;top<CHAT_HEIGHT;top+=chatBandHeight){chatCanvas.setOrigin(CHAT_Y+top);chatCanvas.fillSprite(BG);
      for(const auto& b:timelineBubbles){int y=padding+b.top-chatPosition.offset-top;if(y+b.height<=0||y>=chatBandHeight)continue;drawBubble(chatCanvas,b,y);}
      if(timelineBubbles.empty()){chatCanvas.setTextColor(TFT_WHITE,BG);chatCanvas.drawString("No messages yet.",0,12-top,2);}lcd.pushCanvas(chatCanvas,CHAT_X,CHAT_Y+top);}
  }else {lcd.fillRect(CHAT_X,CHAT_Y,CHAT_WIDTH,CHAT_HEIGHT,BG);lcd.setTextColor(TFT_WHITE,BG);lcd.drawString("Low display memory. Reopen chat.",CHAT_X,CHAT_Y+20,2);}
  lcd.fillRect(311,CHAT_Y,3,CHAT_HEIGHT,BG);if(chatPosition.maximum()>0){int thumb=max(10,CHAT_HEIGHT*CHAT_HEIGHT/chatPosition.height);int top=chatPosition.offset*(CHAT_HEIGHT-thumb)/chatPosition.maximum();lcd.fillRect(311,CHAT_Y+top,3,thumb,ACCENT);}chatLastPaint=millis();
}
void buildTimeline(bool inbox){
  lcd.setTextSize(1);
  chatPosition.viewport=CHAT_HEIGHT;
  String key=activeAddress+(screen==Screen::INBOX?"/inbox":screen==Screen::DIRECT_CHAT?"/dm/"+hexText(directPeer,6):"/ch/"+String(currentChannel));
  bool reset=resetChatView||key!=timelineKey;uint64_t anchorId=0;int within=0;
  if(!reset&&!chatPosition.following)for(const auto& b:timelineBubbles)if(b.top+b.height>chatPosition.offset){anchorId=b.id;within=chatPosition.offset-b.top;break;}
  auto list=visibleMessages(inbox);timelineBubbles.clear();int height=0;
  for(int index:list){auto& m=messages[index];auto flow=chatFlow(m);TimelineBubble b{};
    b.id=(uint64_t(m.outgoing?0x80000000u:m.sequence)<<32)|m.timestamp;b.message=index;b.top=height;
    b.sender=m.outgoing?"You":displayText(flow.text.substring(6,flow.userEnd-2));
    b.body=bubbleBody(flow.text.substring(flow.userEnd));b.time=flow.text.substring(0,5);b.lines=bubbleLines(b.body,CHAT_FONT);
    String delivery=bubbleStatus(m);int metaWidth=lcd.textWidth(b.time+(delivery.length()?"  "+delivery:String("")),1);
    while(b.sender.length()>1&&lcd.textWidth(b.sender,1)>268-18-12-metaWidth)b.sender.remove(b.sender.length()-1);
    int width=lcd.textWidth(b.sender,1)+12+metaWidth;for(const auto& row:b.lines)width=max(width,row.width);
    b.width=min(268,max(92,width+18));b.x=m.outgoing?CHAT_WIDTH-b.width:0;b.height=CHAT_BODY+5+CHAT_GAP+b.lines.size()*CHAT_LINE;height+=b.height;timelineBubbles.push_back(std::move(b));}
  if(reset){chatPosition.reset(height);chatGesture=false;}else{int anchor=0;if(anchorId)for(const auto& b:timelineBubbles)if(b.id==anchorId){anchor=b.top+within;break;}chatPosition.resize(height,anchor);}
  timelineKey=key;resetChatView=false;
}
void refreshChatDelivery(){if(!messagesParked&&messageScreen()){buildTimeline(screen!=Screen::CHAT);paintTimeline();}}
void historyBody(bool inbox){if(messagesParked){lcd.setTextColor(TFT_WHITE,BG);wrapped("Secure weather lookup in progress. Saved chat returns shortly; reception continues.",12,59,6);chatButtons();paintFooter();return;}buildTimeline(inbox);paintTimeline();chatButtons();paintFooter();}
void jumpToLatest(){if(messagesParked)return;chatPosition.latest();paintTimeline();chatButtons();statusLine="Connected";paintFooter();}
void noteTimelineIncoming(const Reply& reply){
  if(!messageScreen()||chatPosition.following)return;protocol::MessageView view;if(!protocol::message(reply.data,reply.length,view))return;
  bool relevant=screen==Screen::CHAT?!view.direct&&view.channel==currentChannel:view.direct&&(screen==Screen::INBOX||!memcmp(reply.data+(reply.code==16?4:1),directPeer,6));if(relevant)chatPosition.newMessages=true;
}
bool handleChatDrag(bool down) {
  if(messagesParked)return false;
  if(!messageScreen()){chatGesture=false;return false;}
  if(displayDimmed)return false;
  if(!down) {
    if(!chatGesture)return false;
    if(millis()-chatLastDown>=70){chatGesture=false;if(chatDetailHold.opens(chatMoved)&&chatTapId){inspectMessage(chatTapId);return true;}paintTimeline();chatButtons();paintFooter();}
    return true;
  }
  if(!chatGesture&&pressed)return false;
  TS_Point raw=touch.getPoint();int x=lroundf(ax*raw.x+bx*raw.y+cx),y=lroundf(ay*raw.x+by*raw.y+cy);
  if(!chatGesture) {
    if(x<CHAT_X||x>=CHAT_X+CHAT_WIDTH||y<CHAT_Y||y>=CHAT_Y+CHAT_HEIGHT)return false;
    chatGesture=true;chatMoved=false;chatStartY=chatLastY=y;chatSample=0;chatTapId=0;chatDetailHold.begin(x,y,millis());
    int row=(y-CHAT_Y+chatPosition.offset-max(0,CHAT_HEIGHT-chatPosition.height));
    for(const auto& b:timelineBubbles)if(row>=b.top&&row<b.top+b.height-CHAT_GAP&&x-CHAT_X>=b.x&&x-CHAT_X<b.x+b.width){chatTapId=b.id;break;}
    for(auto& sample:chatSamples)sample=y;
  }
  lastTouchAt=chatLastDown=millis();
  if(x<-10||x>330||y<-20||y>260){chatDetailHold.eligible=false;return true;}
  chatSamples[chatSample++%3]=constrain(y,0,239);int filtered=scroll_tools::median(chatSamples[0],chatSamples[1],chatSamples[2]);
  if(!chatMoved&&abs(filtered-chatStartY)>=4)chatMoved=true;
  chatDetailHold.observe(x,y,millis(),chatMoved);
  if(chatMoved) {
    int delta=constrain(filtered-chatLastY,-48,48);chatLastY+=delta;bool hadNotice=chatPosition.newMessages;
    chatPosition.drag(delta);
    if(millis()-chatLastPaint>=33){paintTimeline();if(hadNotice!=chatPosition.newMessages)chatButtons();}
  }
  return true;
}

bool scrollUiSelfTest(){
  Screen original=screen;uint8_t originalChannel=currentChannel;screen=Screen::CHAT;currentChannel=0;resetChatView=true;messages.clear();incomingSequence=0;
  for(int i=0;i<20;i++)remember(0,false,"Unit: scrolling fixture",i+1);buildTimeline(false);
  bool ok=chatPosition.following&&chatPosition.offset==chatPosition.maximum()&&timelineBubbles.size()==20&&timelineBubbles[0].height>=50;
  String decorated="@99";for(int i=0;i<7;i++)decorated+="\xf0\x9f\x98\xb1";decorated+=": hello";
  remember(0,false,decorated,21);auto flow=chatFlow(messages.back());
  ok=ok&&flow.text.substring(flow.userEnd)=="hello"&&flow.text.indexOf("U+")<0&&flow.text.indexOf("Unknown")<0;
  messages.pop_back();
  int removedHeight=timelineBubbles[0].height;chatPosition.drag(44);int before=chatPosition.offset;
  remember(0,false,"Unit: arriving fixture",21);buildTimeline(false);ok=ok&&!chatPosition.following&&chatPosition.offset==before;
  Reply different{};different.code=8;different.length=9;different.data[0]=8;different.data[1]=1;noteTimelineIncoming(different);ok=ok&&!chatPosition.newMessages;
  different.data[1]=0;noteTimelineIncoming(different);ok=ok&&chatPosition.newMessages;messages.erase(messages.begin());buildTimeline(false);ok=ok&&chatPosition.offset==before-removedHeight;
  chatPosition.latest();remember(0,false,"Me: A much longer outgoing bubble with a [heart] and [thumbs up] and averylongwordthatmustwrapwithoutlosinganycharacters",22,nullptr,true);buildTimeline(false);
  ok=ok&&chatPosition.following&&chatPosition.offset==chatPosition.maximum()&&!chatPosition.newMessages;
  const auto& b=timelineBubbles.back();ok=ok&&b.x+b.width==CHAT_WIDTH&&b.lines.size()>1&&b.sender=="You";
  for(const auto& row:b.lines)ok=ok&&row.width<=244&&row.end>row.start;
  messages.clear();incomingSequence=0;timelineBubbles.clear();timelineKey="";chatPosition.reset(0);screen=original;currentChannel=originalChannel;resetChatView=true;return ok;
}
bool scrollBandSelfTest(){
  PilotCanvas reference(&lcd),band(&lcd);reference.setColorDepth(16);band.setColorDepth(16);
  if(!reference.createSprite(CHAT_WIDTH,32)||!band.createSprite(CHAT_WIDTH,8)){reference.deleteSprite();band.deleteSprite();Serial.println("Native band fixture allocation failed");return false;}
  messages.push_back({0,false,"",1,{},false,1});TimelineBubble b{};b.message=0;b.x=0;b.width=268;b.height=69;b.sender="Fixture";b.time="12:34";
  bool ok=true;const char* samples[]={"Hello [heart] [smile] [thumbs up] [warning] [check] [SOS] [cat] [hand] [laugh]","> Alice: Meet at the gate\nOn my way [thumbs up]","caf\xc3\xa9 No\xc3\xabl \xc3\x85ngstr\xc3\xb6m [home] [rain] [siren] [scream] [thumbs down] [thanks] [beer] [rocket] [clap] [OK] [muscle] [party]"};
  auto split=bubbleLines("abc\ndef");ok=split.size()==2&&split[0].start==0&&split[0].end==3&&split[1].start==4&&split[1].end==7;
  auto accented=bubbleLines("caf\xc3\xa9");ok=ok&&accented.size()==1&&accented[0].end==5;
  for(const char* sample:samples){b.body=bubbleBody(sample);b.lines=bubbleLines(b.body,CHAT_FONT);b.height=CHAT_BODY+5+CHAT_GAP+b.lines.size()*CHAT_LINE;
    for(int window=0;window<96;window+=32){reference.setOrigin(CHAT_Y+window);reference.fillSprite(BG);drawBubble(reference,b,-5-window);
      for(int top=window;top<window+32;top+=8){band.setOrigin(CHAT_Y+top);band.fillSprite(BG);drawBubble(band,b,-5-top);int offset=pilot_fonts::y(CHAT_Y+top)-pilot_fonts::y(CHAT_Y+window);
        for(int y=0;y<band.nativeHeight();y++)for(int x=0;x<pilot_fonts::x(CHAT_WIDTH);x++)if(reference.native().readPixel(x,offset+y)!=band.native().readPixel(x,y)){if(ok)Serial.printf("Band mismatch: top=%d x=%d y=%d ref=%04x band=%04x\n",top,x,y,reference.native().readPixel(x,offset+y),band.native().readPixel(x,y));ok=false;}
      }
    }
  }
  messages.clear();reference.deleteSprite();band.deleteSprite();return ok;
}
void chatPreview(){
  // Render invented messages only, to USB. Never display/alter user history or send RF.
  auto savedMessages=std::move(messages);auto savedBubbles=std::move(timelineBubbles);auto savedPosition=chatPosition;String savedKey=timelineKey;
  Screen savedScreen=screen;uint8_t savedChannel=currentChannel;bool savedReset=resetChatView;uint32_t savedSequence=incomingSequence;
  messages.clear();screen=Screen::CHAT;currentChannel=0;resetChatView=true;
  remember(0,false,"Alex: Caf\xc3\xa9 at the bridge [sun] [home]",43200);remember(0,false,"Me: > Alex: Cafe at the bridge\nOn my way [thumbs up]",43260,nullptr,true);buildTimeline(false);
  PilotCanvas preview(&lcd);preview.setColorDepth(16);
  if(preview.createSprite(CHAT_WIDTH,8)){
    int nativeWidth=pilot_fonts::x(CHAT_WIDTH),nativeHeight=pilot_fonts::y(CHAT_Y+CHAT_HEIGHT)-pilot_fonts::y(CHAT_Y);
    Serial.printf("PREVIEW %d %d\n",nativeWidth,nativeHeight);
    uint8_t row[480*2];for(int top=0;top<CHAT_HEIGHT;top+=8){preview.setOrigin(CHAT_Y+top);preview.fillSprite(BG);for(const auto& b:timelineBubbles)drawBubble(preview,b,max(0,CHAT_HEIGHT-chatPosition.height)+b.top-chatPosition.offset-top);
      for(int y=0;y<preview.nativeHeight();y++){for(int x=0;x<nativeWidth;x++){uint16_t pixel=preview.native().readPixel(x,y);row[x*2]=pixel>>8;row[x*2+1]=pixel;}Serial.write(row,nativeWidth*2);}}
    Serial.println("\nPREVIEW END");preview.deleteSprite();
  }
  messages=std::move(savedMessages);timelineBubbles=std::move(savedBubbles);chatPosition=savedPosition;timelineKey=savedKey;screen=savedScreen;currentChannel=savedChannel;resetChatView=savedReset;incomingSequence=savedSequence;
}
