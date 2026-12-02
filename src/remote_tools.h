#pragma once
#include <stdint.h>
#include <stddef.h>
#include <string.h>
#include "protocol.h"
namespace remote_tools {
inline uint16_t u16(const uint8_t* p){return uint16_t(p[0])|(uint16_t(p[1])<<8);}
inline int16_t i16(const uint8_t* p){return int16_t(u16(p));}
struct Health {
  uint16_t battery=0,queue=0,errors=0,directDups=0,floodDups=0;
  int16_t noise=0,rssi=0,snr=0;
  uint32_t rx=0,tx=0,txAir=0,uptime=0,floodTx=0,directTx=0,floodRx=0,directRx=0,rxAir=0,rxErrors=0;
  uint8_t groups=0;
};
inline bool health(const uint8_t* p,size_t n,Health& output){
  if(!p||n<24)return false;Health v;v.battery=u16(p);v.queue=u16(p+2);v.noise=i16(p+4);v.rssi=i16(p+6);v.rx=protocol::read32(p+8);v.tx=protocol::read32(p+12);v.txAir=protocol::read32(p+16);v.uptime=protocol::read32(p+20);
  if(n>=40){v.groups|=1;v.floodTx=protocol::read32(p+24);v.directTx=protocol::read32(p+28);v.floodRx=protocol::read32(p+32);v.directRx=protocol::read32(p+36);}
  if(n>=44){v.groups|=2;v.errors=u16(p+40);v.snr=i16(p+42);}if(n>=48){v.groups|=4;v.directDups=u16(p+44);v.floodDups=u16(p+46);}
  if(n>=52){v.groups|=8;v.rxAir=protocol::read32(p+48);}if(n>=56){v.groups|=16;v.rxErrors=protocol::read32(p+52);}output=v;return true;
}
struct Neighbour {uint8_t key[8]{};uint32_t age=0;int8_t snr=0;};
struct Neighbours {uint16_t total=0,count=0;Neighbour rows[4];};
inline bool neighbours(const uint8_t* p,size_t n,uint32_t tag,Neighbours& output){
  if(n<10||p[0]!=0x8c||protocol::read32(p+2)!=tag)return false;Neighbours v;v.total=u16(p+6);v.count=u16(p+8);
  if(v.count>4||v.count>v.total||n!=size_t(10+v.count*13))return false;
  for(int i=0;i<v.count;i++){const auto* q=p+10+i*13;memcpy(v.rows[i].key,q,8);v.rows[i].age=protocol::read32(q+8);v.rows[i].snr=int8_t(q[12]);}output=v;return true;
}
struct Trace {uint8_t width=0,count=0,hashes[64]{};int8_t snr[64]{},finalSnr=0;};
inline bool trace(const uint8_t* p,size_t n,uint32_t tag,uint32_t nonce,const uint8_t* path,size_t length,Trace& output){
  if(!p||!path||n<13||p[0]!=0x89||protocol::read32(p+4)!=tag||protocol::read32(p+8)!=nonce)return false;
  uint8_t width=1u<<(p[3]&3);size_t bytes=p[2];if(width>2||bytes>64||!bytes||bytes%width||bytes!=length)return false;
  size_t count=bytes/width;if(n!=13+bytes+count||memcmp(p+12,path,bytes))return false;Trace v;v.width=width;v.count=count;memcpy(v.hashes,p+12,bytes);memcpy(v.snr,p+12+bytes,count);v.finalSnr=int8_t(p[n-1]);output=v;return true;
}
// Trace visits the saved outbound repeaters, target, then the reverse repeaters.
// The companion hears the final broadcast; its own hash is not another relay.
inline size_t tracePath(uint8_t encoded,const uint8_t* saved,const uint8_t* target,uint8_t* output,uint8_t& flags){
  if(encoded==255)return 0;uint8_t width=(encoded>>6)+1,count=encoded&63;
  if(width>2||size_t(count)*width>64||size_t(2*count+1)*width>64)return 0;
  size_t len=0;memcpy(output,saved,count*width);len=count*width;memcpy(output+len,target,width);len+=width;
  for(int i=count-1;i>=0;i--){memcpy(output+len,saved+i*width,width);len+=width;}flags=width==1?0:1;return len;
}
inline bool selfTest(){
  uint8_t bytes[80]={};bytes[0]=0xa0;bytes[1]=0x0f;bytes[4]=0x92;bytes[5]=0xff;protocol::write32(bytes+20,86400);Health h;
  if(!health(bytes,24,h)||h.battery!=4000||h.noise!=-110||h.uptime!=86400||h.groups||health(bytes,23,h))return false;
  if(!health(bytes,56,h)||h.groups!=31)return false;
  uint8_t path[64],flags=9,target[3]={0xaa,0xbb,0xcc},saved[4]={1,2,3,4};size_t len=tracePath(2,saved,target,path,flags);
  const uint8_t expected[]={1,2,0xaa,2,1};if(len!=5||flags||memcmp(path,expected,5)||tracePath(255,saved,target,path,flags)||tracePath(0x81,saved,target,path,flags))return false;
  len=tracePath(0x42,saved,target,path,flags);const uint8_t wide[]={1,2,3,4,0xaa,0xbb,3,4,1,2};if(len!=10||flags!=1||memcmp(path,wide,10))return false;
  uint8_t response[40]={0x89,0,10,1};protocol::write32(response+4,42);protocol::write32(response+8,99);memcpy(response+12,path,10);for(int i=0;i<5;i++)response[22+i]=uint8_t(-8);response[27]=4;Trace t;
  if(!trace(response,28,42,99,path,10,t)||t.count!=5||t.snr[0]!=-8||t.finalSnr!=4||trace(response,27,42,99,path,10,t)||trace(response,28,43,99,path,10,t))return false;
  uint8_t near[23]={0x8c,0};protocol::write32(near+2,42);near[6]=2;near[8]=1;near[10]=0xaa;near[22]=uint8_t(-4);Neighbours ns;
  if(!neighbours(near,23,42,ns)||ns.total!=2||ns.count!=1||ns.rows[0].snr!=-4||neighbours(near,22,42,ns)||neighbours(near,23,41,ns))return false;
  return true;
}
}
