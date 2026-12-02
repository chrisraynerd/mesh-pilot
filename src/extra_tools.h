#pragma once
#include <stdint.h>
#include <stddef.h>
#include <string.h>
#include <string>
#include "protocol.h"
namespace extra {
struct Saved {bool direct=false,outgoing=false;uint8_t channel=255,peer[6]{};uint32_t time=0;size_t text=0;};
inline bool saved(const uint8_t* p,size_t n,Saved& out){
  if(!n)return false;Saved v;protocol::MessageView m;
  if(protocol::message(p,n,m)){v.direct=m.direct;v.channel=m.channel;v.time=m.timestamp;v.text=m.textOffset;if(v.direct)memcpy(v.peer,p+(p[0]==16?4:1),6);}
  else if(n>=6&&(p[0]==0xf0||p[0]==0xf1)){v.channel=p[1];v.time=protocol::read32(p+2);v.text=6;v.outgoing=true;}
  else if(n>=11&&(p[0]==0xf2||p[0]==0xf3)){v.direct=v.outgoing=true;memcpy(v.peer,p+1,6);v.time=protocol::read32(p+7);v.text=11;}
  else return false;if(!v.direct&&v.channel>=40)return false;out=v;return true;
}
inline bool phrase(const char* p,size_t size=121){if(!p||!size||p[size-1])return false;for(size_t i=0;i<size-1&&p[i];i++)if(uint8_t(p[i])<32||uint8_t(p[i])>126)return false;return true;}
inline bool append(const std::string& draft,const std::string& phrase,std::string& result){
  if(phrase.empty())return false;std::string next=draft;if(next.size()&&next.back()!=' '&&next.back()!='\n')next+=' ';next+=phrase;if(next.size()>120)return false;result=next;return true;
}
struct AlertConfig {uint8_t key[16]{};bool enabled=false;uint32_t armed=0,ack=0;};
struct AlertPending {uint32_t last=0,time=0,offset=0xffffffffu;uint16_t count=0;};
inline bool alert(const AlertConfig& c,AlertPending& p,uint32_t sequence,uint32_t time,uint32_t offset){
  if(!c.enabled||!sequence||sequence<=c.armed||sequence<=c.ack||sequence<=p.last)return false;
  p.last=sequence;p.time=time;p.offset=offset;if(p.count<65535)p.count++;return true;
}
inline void encode(const AlertConfig& c,uint8_t* b){memcpy(b,c.key,16);b[16]=c.enabled;protocol::write32(b+17,c.armed);protocol::write32(b+21,c.ack);}
inline bool decode(const uint8_t* b,AlertConfig& c){if(b[16]>1)return false;memcpy(c.key,b,16);c.enabled=b[16];c.armed=protocol::read32(b+17);c.ack=protocol::read32(b+21);return true;}
inline bool selfTest(){
  std::string out="kept";if(!append("> A: quote\n","I'm safe.",out)||out!="> A: quote\nI'm safe."||append(std::string(120,'x'),"x",out))return false;
  AlertConfig c;c.enabled=true;c.armed=10;c.ack=12;AlertPending p;
  if(alert(c,p,11,100,1)||!alert(c,p,13,100,1)||alert(c,p,13,100,1)||p.count!=1||!alert(c,p,14,101,2))return false;
  c.ack=p.last;p={};if(alert(c,p,14,101,2)||!alert(c,p,15,102,3))return false;
  uint8_t bytes[25];encode(c,bytes);AlertConfig d;if(!decode(bytes,d)||!d.enabled||d.armed!=10||d.ack!=14)return false;bytes[16]=2;if(decode(bytes,d))return false;
  uint8_t msg[]={8,0,0,0,7,0,0,0,'A',':',' ','x'};Saved v;
  return saved(msg,sizeof(msg),v)&&!v.direct&&!v.outgoing&&v.text==8&&v.time==7&&!saved(msg,7,v);
}
}
