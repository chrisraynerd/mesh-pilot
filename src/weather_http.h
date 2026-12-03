#pragma once
#include <string>
#include <cstdint>
namespace weather_http {
// A bounded, byte-at-a-time HTTP response decoder. TLS authentication is the
// transport's responsibility; redirects and compressed bodies are never used.
class Response {
  enum State { STATUS, HEADERS, FIXED, CLOSED, SIZE, CHUNK, CR, LF, TRAILERS, DONE, BAD } state=STATUS;
  std::string line;
  size_t headerBytes=0, remaining=0;
  bool lengthSeen=false,chunked=false,typeSeen=false;
  static std::string lower(std::string s){for(auto& c:s)if(c>='A'&&c<='Z')c+=32;return s;}
  static std::string trim(const std::string& s){size_t a=s.find_first_not_of(" \t"),b=s.find_last_not_of(" \t");return a==std::string::npos?"":s.substr(a,b-a+1);}
  bool number(const std::string& s,unsigned base,size_t& value){value=0;if(s.empty())return false;for(char c:s){unsigned d=c>='0'&&c<='9'?c-'0':c>='a'&&c<='f'?c-'a'+10:c>='A'&&c<='F'?c-'A'+10:99;if(d>=base||value>(4096-d)/base)return false;value=value*base+d;}return true;}
  void finishLine(){
    if(state==STATUS){if(line.size()<12||(line.compare(0,9,"HTTP/1.0 ")&&line.compare(0,9,"HTTP/1.1 "))||line.compare(9,3,"200")||(line.size()>12&&line[12]!=' ')){state=BAD;return;}state=HEADERS;}
    else if(state==HEADERS){
      if(line.empty()){if(!typeSeen||(chunked&&lengthSeen)){state=BAD;return;}state=chunked?SIZE:lengthSeen?(remaining?FIXED:DONE):CLOSED;}
      else {size_t colon=line.find(':');if(colon==std::string::npos||!colon||line[0]==' '||line[0]=='\t'){state=BAD;return;}std::string name=lower(line.substr(0,colon)),value=lower(trim(line.substr(colon+1)));
        if(name=="content-length"){if(lengthSeen||!number(value,10,remaining)){state=BAD;return;}lengthSeen=true;}
        else if(name=="transfer-encoding"){if(chunked||value!="chunked"){state=BAD;return;}chunked=true;}
        else if(name=="content-encoding"&&value!="identity"){state=BAD;return;}
        else if(name=="content-type"){if(typeSeen||value.substr(0,value.find(';'))!="application/json"){state=BAD;return;}typeSeen=true;}
      }
    }else if(state==SIZE){size_t semicolon=line.find(';');if(!number(line.substr(0,semicolon),16,remaining)||remaining>4096-body.size()){state=BAD;return;}state=remaining?CHUNK:TRAILERS;}
    else if(state==TRAILERS){if(line.empty())state=DONE;else if(line.find(':')==std::string::npos)state=BAD;}
    line.clear();
  }
public:
  std::string body;
  bool done() const{return state==DONE;}
  bool failed() const{return state==BAD;}
  void feed(uint8_t c){
    if(done()||failed())return;
    if(state==FIXED||state==CLOSED||state==CHUNK){if(body.size()>=4096){state=BAD;return;}body+=char(c);if(state!=CLOSED&&!--remaining)state=state==CHUNK?CR:DONE;return;}
    if(state==CR){state=c=='\r'?LF:BAD;return;}if(state==LF){state=c=='\n'?SIZE:BAD;return;}
    if(++headerBytes>4096||line.size()>=512){state=BAD;return;}
    if(c=='\n'){if(line.empty()||line.back()!='\r'){state=BAD;return;}line.pop_back();finishLine();}
    else if(!c||(c<32&&c!='\r'&&c!='\t'))state=BAD;else line+=char(c);
  }
  bool eof(){if(state==CLOSED&&!body.empty())state=DONE;return done()&&!body.empty();}
};
inline bool decode(const std::string& wire,bool valid,const std::string& text="{}"){Response r;for(unsigned char c:wire)r.feed(c);bool ok=r.eof();return ok==valid&&(!ok||r.body==text);}
inline bool selfTest(){
  const std::string h="HTTP/1.1 200 OK\r\nContent-Type: application/json\r\n";
  return decode(h+"Content-Length: 2\r\n\r\n{}",true)&&decode(h+"Transfer-Encoding: chunked\r\n\r\n1\r\n{\r\n1;x=y\r\n}\r\n0\r\nX-Test: yes\r\n\r\n",true)
    &&decode(h+"\r\n{}",true)&&decode(h+"Content-Length: 3\r\n\r\n{}",false)&&decode(h+"Content-Length: 4097\r\n\r\n",false)
    &&decode(h+"Transfer-Encoding: chunked\r\nContent-Length: 2\r\n\r\n{}",false)&&decode(h+"Content-Encoding: gzip\r\n\r\n{}",false)
    &&decode("HTTP/1.1 302 Found\r\nContent-Type: application/json\r\n\r\n{}",false)&&decode(h+"Transfer-Encoding: chunked\r\n\r\n2\r\n{}\r\n",false)
    &&decode(h+"Transfer-Encoding: chunked\r\n\r\n10000\r\n",false)&&decode(h+"\r\n"+std::string(4097,'x'),false)
    &&decode(h+std::string(513,'x')+"\r\n\r\n{}",false)&&decode(h+"Content-Length: -1\r\n\r\n{}",false)
    &&decode("HTTP/1.1 200 OK\r\n\r\n{}",false)&&decode(h+"Content-Length: 2\r\nContent-Length: 2\r\n\r\n{}",false);
}
}
