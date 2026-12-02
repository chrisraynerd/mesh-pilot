#pragma once
#include <stdint.h>
#include <stddef.h>
#include <string.h>
#include <stdlib.h>
#include <math.h>
#include <string>
#include "protocol.h"
namespace radio_tools {
struct Self {char name[33]{};int8_t power=0,maxPower=0;int32_t latitude=0,longitude=0;uint32_t frequency=0,bandwidth=0;uint8_t sf=0,cr=0,multiAck=0,locationPolicy=0,telemetry=0,manualAdd=0;};
inline bool params(uint32_t f,uint32_t b,uint8_t sf,uint8_t cr){return f>=150000&&f<=2500000&&b>=7000&&b<=500000&&sf>=5&&sf<=12&&cr>=5&&cr<=8;}
inline bool self(const uint8_t* p,size_t n,Self& out){if(n<58||p[0]!=5)return false;Self s;s.power=int8_t(p[2]);s.maxPower=int8_t(p[3]);s.latitude=int32_t(protocol::read32(p+36));s.longitude=int32_t(protocol::read32(p+40));s.multiAck=p[44];s.locationPolicy=p[45];s.telemetry=p[46];s.manualAdd=p[47];s.frequency=protocol::read32(p+48);s.bandwidth=protocol::read32(p+52);s.sf=p[56];s.cr=p[57];memcpy(s.name,p+58,n-58<32?n-58:32);if(!params(s.frequency,s.bandwidth,s.sf,s.cr)||s.latitude<-90000000||s.latitude>90000000||s.longitude<-180000000||s.longitude>180000000)return false;out=s;return true;}
inline void other(const Self& s,uint8_t location,uint8_t* p){p[0]=38;p[1]=s.manualAdd;p[2]=s.telemetry;p[3]=location;p[4]=s.multiAck;}
inline bool number(const char* text,double low,double high,double& value){if(!text||!*text)return false;char* end=nullptr;double v=strtod(text,&end);if(end==text||*end||!isfinite(v)||v<low||v>high)return false;value=v;return true;}
inline bool integer(const char* text,int low,int high,int& value){double v;if(!number(text,low,high,v)||floor(v)!=v)return false;value=int(v);return true;}
inline bool pin(const char* p){if(!p||strlen(p)!=6||p[0]=='0')return false;for(int i=0;i<6;i++)if(p[i]<'0'||p[i]>'9')return false;return true;}
inline bool command(const std::string& s){if(s.empty()||s.size()>120)return false;for(unsigned char c:s)if(c<32||c>126)return false;return true;}
inline bool sensitive(std::string s){for(auto& c:s)if(c>='A'&&c<='Z')c+=32;return s.find("password")!=std::string::npos||s.find("passwd")!=std::string::npos||s.find("secret")!=std::string::npos||s.find("priv")!=std::string::npos||s.find("prv.")!=std::string::npos||s.find("token")!=std::string::npos;}
inline bool cliMessage(const uint8_t* p,size_t n,const uint8_t* peer,bool plain,size_t& offset,uint32_t& timestamp){if(!n||(p[0]!=7&&p[0]!=16))return false;size_t base=p[0]==16?4:1;if(n<base+12||memcmp(p+base,peer,6))return false;uint8_t type=p[base+7];if(type!=1&&!(plain&&type==0))return false;offset=base+12;timestamp=protocol::read32(p+base+8);return true;}
inline bool login(const uint8_t* p,size_t n,const uint8_t* key,uint8_t& permissions){if(n<8||(p[0]!=0x85&&p[0]!=0x86)||memcmp(p+2,key,6))return false;permissions=p[0]==0x85?p[1]:0;return true;}
inline uint32_t timeout(uint32_t estimated){return estimated>115000?120000:estimated<10000?15000:estimated+5000;}
inline uint32_t be(const uint8_t* p,size_t n){uint32_t v=0;for(size_t i=0;i<n;i++)v=(v<<8)|p[i];return v;}
inline int32_t sign(uint32_t v,size_t n){if(n<4&&(v&(1u<<(n*8-1))))v|=0xffffffffu<<(n*8);return int32_t(v);}
struct Reading {uint8_t channel=0,type=0,parts=1;float value[3]{};uint32_t raw=0;};
struct Telemetry {Reading rows[24];uint8_t count=0;bool partial=false;};
inline int size(uint8_t type){switch(type){case 0:case 1:case 102:case 104:case 120:case 142:return 1;case 2:case 3:case 101:case 103:case 115:case 116:case 117:case 121:case 125:case 128:case 132:return 2;case 100:case 118:case 130:case 131:case 133:return 4;case 113:case 134:return 6;case 135:return 3;case 136:return 9;default:return 0;}}
inline Telemetry telemetry(const uint8_t* p,size_t n){Telemetry t;size_t i=0;while(i<n){if(!p[i])break;if(n-i<2){t.partial=true;break;}uint8_t channel=p[i++],type=p[i++];int len=size(type);if(!len||size_t(len)>n-i||t.count==24){t.partial=true;break;}Reading r;r.channel=channel;r.type=type;
  if(type==113||type==134||type==135||type==136){r.parts=3;int width=len/3;for(int k=0;k<3;k++)r.value[k]=type==135?float(p[i+k]):float(sign(be(p+i+k*width,width),width))/(type==113?1000.0f:type==134?100.0f:k==2?100.0f:10000.0f);}
  else {r.raw=be(p+i,len);bool isSigned=type==2||type==3||type==103||type==116||type==117||type==121;float scale=type==2||type==3||type==116?100:type==103||type==115?10:type==104?2:type==117||type==130||type==131?1000:1;r.value[0]=(isSigned?float(sign(be(p+i,len),len)):float(be(p+i,len)))/scale;}
  i+=len;t.rows[t.count++]=r;
}return t;}
inline const char* readingName(uint8_t type){switch(type){case 0:return "Digital in";case 1:return "Digital out";case 2:return "Analog in";case 3:return "Analog out";case 100:return "Sensor";case 101:return "Light lux";case 102:return "Presence";case 103:return "Temp C";case 104:return "Humidity %";case 113:return "Accel g";case 115:return "Pressure hPa";case 116:return "Voltage V";case 117:return "Current A";case 118:return "Frequency Hz";case 120:return "Percent";case 121:return "Altitude m";case 125:return "Conc ppm";case 128:return "Power W";case 130:return "Distance m";case 131:return "Energy kWh";case 132:return "Direction deg";case 133:return "Unix time";case 134:return "Gyro deg/s";case 135:return "RGB";case 136:return "GPS lat/lon/m";case 142:return "Switch";default:return "Unknown";}}
inline bool selfTest(){double d;int v;if(!number("-2.5",-3,3,d)||d!=-2.5||number("nan",-3,3,d)||number("2x",0,3,d)||integer("1.5",0,3,v)||!pin("123456")||pin("000000"))return false;
 uint8_t s[59]={5};protocol::write32(s+48,869618);protocol::write32(s+52,62500);s[56]=8;s[57]=5;s[58]='X';Self a;if(!self(s,59,a)||a.frequency!=869618||strcmp(a.name,"X")||self(s,57,a))return false;
 a.manualAdd=4;a.telemetry=5;a.multiAck=6;uint8_t settings[5];other(a,1,settings);const uint8_t expected[]={38,4,5,1,6};if(memcmp(settings,expected,5))return false;
 const uint8_t lpp[]={1,103,0xff,0x9c,2,116,1,0x90,3,117,0xff,0x9c};auto t=telemetry(lpp,sizeof(lpp));if(t.count!=3||t.partial||t.rows[0].value[0]!=-10||t.rows[1].value[0]!=4||fabs(t.rows[2].value[0]+0.1)>0.0001)return false;
 t=telemetry(lpp,sizeof(lpp)-1);if(t.count!=2||!t.partial)return false;
 return timeout(0)==15000&&timeout(0xffffffff)==120000&&command("get radio")&&!command("get radio\nreboot")&&sensitive("set password x");
}
}
