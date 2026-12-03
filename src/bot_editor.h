#pragma once
// One channel cached at a time: fully editable commands without 40 copies in RAM.
bot_edit::Channel commandConfig;
int commandConfigSlot=-1;
String commandConfigRadio;
uint8_t commandConfigKey[16]{};
bool commandConfigFailed=false;
String botPreview,botQueuedTemplate;
bot_edit::Values botQueuedValues;
uint32_t commandResetUntil=0;
const char* botCommandName(int i);
void botCheckbox(int x,int y,int width,const String& label,bool checked);
const char* effectiveAlias(int slot,int kind){
  if(commandConfig.commands[kind].aliases[0])return commandConfig.commands[kind].aliases;
  auto& c=botChannels[slot];return kind==0?c.test:kind==2||kind==3?c.words[kind-2]:bot::fixedAliases(kind);
}
String commandPath(int slot){char ext[20];snprintf(ext,sizeof(ext),".botcmd%02d",slot);return fieldPath(ext);}
bool readCommandFile(const String& path,const uint8_t* fingerprint,bot_edit::Channel& output){
  FieldReader r(path,"MBC1",11,1670);if(r.count!=11)return false;
  uint8_t stored[8]{};r.get(stored,8);std::unique_ptr<bot_edit::Channel> loaded(new(std::nothrow) bot_edit::Channel);if(!loaded)return false;
  for(auto& c:loaded->commands){r.get(reinterpret_cast<uint8_t*>(c.aliases),49);r.get(reinterpret_cast<uint8_t*>(c.reply),101);}
  if(!r.finish()||!bot_edit::valid(*loaded))return false;
  // A changed channel key starts with inherited defaults; never use its old bot.
  if(memcmp(stored,fingerprint,8))output={};else output=*loaded;return true;
}
bool writeCommandFile(const String& path,const uint8_t* fingerprint,const bot_edit::Channel& config){
  if(!bot_edit::valid(config))return false;FieldWriter w(path,"MBC1",11);w.put(fingerprint,8);
  for(const auto& c:config.commands){w.put(reinterpret_cast<const uint8_t*>(c.aliases),49);w.put(reinterpret_cast<const uint8_t*>(c.reply),101);}return w.finish();
}
bool loadCommandConfig(int slot){
  if(slot<0||slot>=40)return false;
  if(!client){if(commandConfigSlot!=slot){commandConfig={};commandConfigSlot=slot;}return true;}
  if(commandConfigSlot==slot&&commandConfigRadio==activeAddress&&!memcmp(commandConfigKey,channelKeys[slot],16))return !commandConfigFailed;
  commandConfigSlot=slot;commandConfigRadio=activeAddress;memcpy(commandConfigKey,channelKeys[slot],16);commandConfig={};commandConfigFailed=false;
  uint8_t fingerprint[8];bool ok=draft_tools::fingerprint(channelKeys[slot],fingerprint);
  String path=commandPath(slot);if(ok&&storageReady&&LittleFS.exists(path))ok=readCommandFile(path,fingerprint,commandConfig);
  if(!ok){commandConfigFailed=true;botEnabled[slot]=false;botInfo="Command settings unreadable; bot paused.";}return ok;
}
bool saveCommandConfig(){
  if(fixtureMode||!client)return true;
  uint8_t fingerprint[8];bool ok=draft_tools::fingerprint(channelKeys[botSelected],fingerprint)&&writeCommandFile(commandPath(botSelected),fingerprint,commandConfig);
  if(!ok){botEnabled[botSelected]=false;botInfo="Commands not saved; channel bot paused.";}return ok;
}
bool aliasAvailable(int slot,int kind,const String& aliases){
  if(!bot_edit::aliases(aliases.c_str())){botInfo="Use comma-separated words (48 chars max).";return false;}
  for(int i=0;i<11;i++)if(i!=kind&&bot::overlap(aliases.c_str(),effectiveAlias(slot,i))){botInfo="A trigger belongs to another command.";return false;}return true;
}
int configuredCommand(int slot,const bot::Trigger& trigger,std::string& argument){
  const int order[]={2,3,0,1,4,5,6,7,8,9,10};
  for(int i:order)if((botChannels[slot].flags&(1u<<i))&&bot_edit::match(trigger.body,effectiveAlias(slot,i),i==4,argument))return i;return -1;
}
bot_edit::Values replyValues(int slot,const bot::Trigger& t,const String& standard){
  bot_edit::Values v;v.location=botChannels[slot].place;v.sender=t.sender.substr(0,24);v.hops=t.hops<0?"unknown":String(t.hops).c_str();v.snr=t.hasSnr?String(t.snr/4.0f,2).c_str():"unavailable";
  v.battery=haveBattery?(String(batteryMv/1000.0f,2)+" V").c_str():"unavailable";v.uptime=String(uint32_t(esp_timer_get_time()/60000000ULL)).c_str();v.version="0.28.1";v.standard=standard.c_str();
  for(int i=0;i<11;i++)if(botChannels[slot].flags&(1u<<i)){String alias=effectiveAlias(slot,i);int comma=alias.indexOf(',');alias=comma<0?alias:alias.substring(0,comma);if(v.commands.size()+alias.length()+1>100)break;if(v.commands.size())v.commands+=' ';v.commands+=alias.c_str();}return v;
}
bool configuredReply(int slot,int kind,const bot::Trigger& t,const String& standard,String& result){
  const char* pattern=commandConfig.commands[kind].reply;auto values=replyValues(slot,t,standard);
  if(kind==4){botQueuedTemplate=pattern;botQueuedValues=values;return true;}
  if(!pattern[0]){result="[bot] "+standard;return true;}
  std::string text;if(!bot_edit::render(pattern,values,text)){botInfo="Expanded reply exceeds 120 bytes; edit it.";return false;}result="[bot] "+String(text.c_str());return true;
}
void finishConfiguredWeather(const String& message){
  botQueuedValues.weather=botQueuedValues.standard=message.c_str();std::string text;
  // Keep the complete weather/cache/error report if custom wording is too long.
  if(botQueuedTemplate.length()&&bot_edit::render(botQueuedTemplate.c_str(),botQueuedValues,text))botReply="[bot] "+String(text.c_str());
  else botReply="[bot] "+message;botQueuedTemplate="";botQueuedValues={};
}
String editableReply(int kind){
  if(commandConfig.commands[kind].reply[0])return commandConfig.commands[kind].reply;
  if(kind==2||kind==3)return botChannels[botSelected].replies[kind-2];return bot_edit::example(kind);
}
void previewCommand(){
  if(!loadCommandConfig(botSelected))return;
  bot::Trigger t;t.sender="Alex (example)";t.hops=2;t.hasSnr=true;t.snr=20;
  auto v=replyValues(botSelected,t,"");v.weather="EXAMPLE Ramsbottom: 8C cloudy. Open-Meteo";
  std::string automatic;
  String example=botCommandSelected==2||botCommandSelected==3?String(botChannels[botSelected].replies[botCommandSelected-2]):String(bot_edit::example(botCommandSelected));
  if(bot_edit::render(example.c_str(),v,automatic))v.standard=automatic;
  else v.standard="Example automatic reply";
  String pattern=editableReply(botCommandSelected);std::string rendered;
  botPreview=bot_edit::render(pattern.c_str(),v,rendered)?"[bot] "+String(rendered.c_str()):String("Reply too long after inserting values.");
  screen=Screen::BOT_PREVIEW;header("Reply preview / example");wrapped(botPreview,12,45,8);smallButton(12,177,100,28,"Back");lcd.setTextColor(TFT_WHITE,BG);lcd.drawString("Example only; no lookup or radio transmission.",12,215,1);
}
void drawBotReplySettings(){
  if(!loadCommandConfig(botSelected))return;screen=Screen::BOT_REPLY;header("Reply settings");
  smallButton(12,42,296,30,"Edit reply template");smallButton(12,80,142,30,"Preview");smallButton(160,80,148,30,"Channel place");
  lcd.setTextColor(TFT_WHITE,BG);lcd.drawString("{location} {sender} {hops} {snr}",12,121,1);lcd.drawString("{battery} {uptime} {version} {commands}",12,140,1);lcd.drawString(botCommandSelected==4?"Keep {weather} or {default} for weather data.":"{default} inserts the automatic reply.",12,159,1);
  smallButton(12,183,100,28,"Back");lcd.setTextColor(TFT_WHITE,BG);lcd.drawString(botInfo.substring(0,49),12,220,1);
}
bool botEditorTouch(int x,int y){
  if(screen==Screen::BOT_PREVIEW){if(x>=12&&x<=112&&y>=177&&y<=205)drawBotCommandEdit();return true;}
  if(screen!=Screen::BOT_REPLY)return false;
  if(x>=12&&x<=308&&y>=42&&y<=72){textPurpose=11;editorReturn=Screen::BOT_REPLY;editText=editableReply(botCommandSelected);textLimit=100;upperCase=symbols=false;credentialSymbols=0;drawTextEditor();}
  else if(y>=80&&y<=110){if(x>=12&&x<=154)previewCommand();else if(x>=160&&x<=308){textPurpose=9;editorReturn=Screen::BOT_REPLY;editText=botChannels[botSelected].place;textLimit=24;upperCase=symbols=false;drawTextEditor();}}
  else if(x>=12&&x<=112&&y>=183&&y<=211)drawBotCommandEdit();return true;
}
bool botEditorStorageSelfTest(){
  if(!storageReady||!journalPath.length()||weatherBusyForDiagnostics())return false;
  std::unique_ptr<bot_edit::Channel> sample(new(std::nothrow) bot_edit::Channel),loaded(new(std::nothrow) bot_edit::Channel);if(!sample||!loaded)return false;
  const String path="/meshpilot-command-fixture.bin";uint8_t fingerprint[8]={1,2,3,4,5,6,7,8};
  strcpy(sample->commands[4].aliases,"wx,weather,forecast");strcpy(sample->commands[4].reply,"WX: {weather}");strcpy(sample->commands[5].aliases,"ping,poke");strcpy(sample->commands[5].reply,"Hello {sender} in {location}");
  bool ok=writeCommandFile(path,fingerprint,*sample)&&readCommandFile(path,fingerprint,*loaded)&&!memcmp(sample.get(),loaded.get(),sizeof(*sample));
  fingerprint[0]^=1;ok=readCommandFile(path,fingerprint,*loaded)&&!loaded->commands[4].aliases[0]&&ok;fingerprint[0]^=1;
  ok=readCommandFile(path,fingerprint,*loaded)&&ok;
  File f=LittleFS.open(path,"r+");if(f){f.seek(25);f.write(uint8_t(0xff));f.close();}else ok=false;
  ok=!readCommandFile(path,fingerprint,*loaded)&&!memcmp(sample.get(),loaded.get(),sizeof(*sample))&&ok;
  if(LittleFS.exists(path))LittleFS.remove(path);if(LittleFS.exists(path+".tmp"))LittleFS.remove(path+".tmp");return ok;
}
