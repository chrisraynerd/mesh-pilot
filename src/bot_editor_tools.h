#pragma once
#include <string>
#include <stdint.h>
#include <string.h>
#include "bot_tools.h"
namespace bot_edit {
constexpr size_t COUNT=11,ALIASES=48,REPLY=100,MAX_BODY=114;
struct Command {char aliases[49]{};char reply[101]{};};
struct Channel {Command commands[COUNT];};
inline bool aliases(const std::string& s){
  if(s.empty()||s.size()>ALIASES)return false;size_t start=0;
  while(true){size_t end=s.find(',',start);auto word=s.substr(start,end==std::string::npos?end:end-start);if(!bot::keyword(word))return false;
    if(bot::matches(word,s.substr(0,start).c_str()))return false;if(end==std::string::npos)return true;start=end+1;}
}
inline bool match(const std::string& input,const char* words,bool arguments,std::string& argument){
  auto s=bot::normalized(input);size_t split=s.find(' ');auto word=arguments?s.substr(0,split):s;
  if(!bot::matches(word,words))return false;argument=arguments&&split!=std::string::npos?s.substr(split+1):"";return true;
}
struct Values {std::string location,sender,hops,snr,battery,uptime,version,commands,weather,standard;};
inline const std::string* value(const std::string& name,const Values& v){
  if(name=="location")return &v.location;if(name=="sender")return &v.sender;if(name=="hops")return &v.hops;if(name=="snr")return &v.snr;
  if(name=="battery")return &v.battery;if(name=="uptime")return &v.uptime;if(name=="version")return &v.version;if(name=="commands")return &v.commands;
  if(name=="weather")return &v.weather;if(name=="default")return &v.standard;return nullptr;
}
inline bool validTemplate(const std::string& s,bool weather=false){
  if(s.empty()||s.size()>REPLY)return false;Values v;bool weatherFound=false;
  for(size_t i=0;i<s.size();i++){
    if(uint8_t(s[i])<32||uint8_t(s[i])>126||s[i]=='}')return false;
    if(s[i]=='{'){size_t end=s.find('}',i+1);if(end==std::string::npos)return false;auto token=s.substr(i+1,end-i-1);if(!value(token,v))return false;
      if(token=="weather"&&!weather)return false;if(token=="weather"||token=="default")weatherFound=true;i=end;}
  }return !weather||weatherFound;
}
inline bool render(const std::string& pattern,const Values& v,std::string& result){
  std::string out;out.reserve(MAX_BODY);
  for(size_t i=0;i<pattern.size();i++){
    if(pattern[i]=='{'){size_t end=pattern.find('}',i+1);if(end==std::string::npos)return false;auto* p=value(pattern.substr(i+1,end-i-1),v);if(!p)return false;if(out.size()+p->size()>MAX_BODY)return false;out+=*p;i=end;}
    else {if(out.size()==MAX_BODY||pattern[i]=='}')return false;out+=pattern[i];}
  }if(out.empty())return false;result=out;return true;
}
inline const char* factoryAliases(int kind){return kind==0?"test,testing":kind==2?"info,about":kind==3?"":bot::fixedAliases(kind);}
inline const char* example(int kind){switch(kind){case 0:return "Seen in {location}; {hops} hops; SNR {snr} dB. RX only.";case 1:return "Commands: {commands}";case 2:return "Mesh Pilot community node.";case 3:return "Your reply here";case 4:return "{weather}";case 5:return "pong";case 6:return "ping";case 7:return "Battery {battery}; uptime {uptime} min. Reach unconfirmed.";case 8:return "Battery: {battery}";case 9:return "Display uptime: {uptime} min.";default:return "Mesh Pilot {version}.";}}
inline bool validText(const char* p,size_t n){if(p[n-1])return false;for(size_t i=0;i<n-1&&p[i];i++)if(uint8_t(p[i])<32||uint8_t(p[i])>126)return false;return true;}
inline bool valid(const Channel& c){for(size_t i=0;i<COUNT;i++){const auto& v=c.commands[i];if(!validText(v.aliases,49)||!validText(v.reply,101)||(v.aliases[0]&&!aliases(v.aliases))||(v.reply[0]&&!validTemplate(v.reply,i==4)))return false;}return true;}
inline bool selfTest(){
  if(!aliases("test,testing,check")||aliases("test,test")||aliases("test,,check")||aliases("test,")||aliases("too long a word"))return false;
  std::string arg;if(!match(" !WX Ramsbottom ","wx,weather",true,arg)||arg!="ramsbottom"||match("wxplease", "wx,weather",true,arg)||match("ping now","ping",false,arg))return false;
  if(!match("TESTING","test,testing",false,arg)||!arg.empty())return false;
  if(!validTemplate("Seen in {location}; {hops} hops")||validTemplate("{typo}")||validTemplate("{location")||validTemplate("stray}")||validTemplate("{weather}")||!validTemplate("WX: {weather}",true)||validTemplate("Sunny",true))return false;
  Values v;v.location="Ramsbottom";v.hops="2";v.snr="5.00";v.sender="{snr}";v.weather="CACHED 12m; report. Open-Meteo";std::string out;
  if(!render("{sender}: {location}; {hops} hops",v,out)||out!="{snr}: Ramsbottom; 2 hops")return false;
  if(!render("{weather}",v,out)||out.find("CACHED")==std::string::npos||out.find("Open-Meteo")==std::string::npos)return false;
  out="keep";v.standard=std::string(115,'a');if(render("{default}",v,out)||out!="keep")return false;v.standard=std::string(114,'a');if(!render("{default}",v,out)||out.size()!=114)return false;
  Channel c;strcpy(c.commands[5].aliases,"ping,poke");strcpy(c.commands[5].reply,"Hello {sender}");if(!valid(c))return false;c.commands[5].aliases[48]='x';return !valid(c);
}
}
