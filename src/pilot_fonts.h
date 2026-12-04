#pragma once
#include <TFT_eSPI.h>
#include "display_tools.h"
#include "text_render.h"
namespace pilot_fonts {
#ifdef MESH_PILOT_ESP32_035
inline int x(int v){return display_tools::x(v);}
inline int y(int v){return display_tools::y(v);}
inline int logicalWidth(int pixels){return (pixels*2+2)/3;}
inline int height(uint8_t font){return font==2?21:font==3?18:12;}
inline int nativeHeight(uint8_t font){return font==2?28:font==3?24:16;}
#else
inline int x(int v){return v;}inline int y(int v){return v;}
inline int logicalWidth(int pixels){return pixels;}
inline int height(uint8_t font){return font==2?19:font==3?17:11;}
inline int nativeHeight(uint8_t font){return height(font);}
#endif
inline char base(uint32_t cp){auto v=text_render::latin(cp);return v.base?v.base:cp>=32&&cp<=126?char(cp):'?';}
inline uint32_t next(const String& s,size_t& i){return text_render::next(reinterpret_cast<const uint8_t*>(s.c_str()),s.length(),i);}
inline int advance(TFT_eSPI& target,char c,uint8_t font){
#ifdef MESH_PILOT_ESP32_035
  if(font==2)return pgm_read_byte(&FreeSans12pt7bGlyphs[c-32].xAdvance);
  if(font==3)return pgm_read_byte(&FreeSans9pt7bGlyphs[c-32].xAdvance);
  font=2;
#else
  if(font==3)font=2;
#endif
  char glyph[2]={c,0};return target.textWidth(glyph,font);
}
inline int nativeWidth(TFT_eSPI& target,const String& text,uint8_t font){
  int width=0;for(size_t i=0;i<text.length();)width+=advance(target,base(next(text,i)),font);return width;
}
inline void accent(TFT_eSprite& t,text_render::Accent a,int mid,int y,int bottom,int w,uint16_t fg){
  using namespace text_render;
  if(a==GRAVE)t.drawLine(mid-2,y,mid,y+2,fg);
  else if(a==ACUTE)t.drawLine(mid+2,y,mid,y+2,fg);
  else if(a==CIRCUMFLEX){t.drawLine(mid-2,y+2,mid,y,fg);t.drawLine(mid,y,mid+2,y+2,fg);}
  else if(a==TILDE){t.drawLine(mid-3,y+1,mid-1,y,fg);t.drawLine(mid-1,y,mid+1,y+1,fg);t.drawLine(mid+1,y+1,mid+3,y,fg);}
  else if(a==DIAERESIS){t.drawPixel(mid-2,y+1,fg);t.drawPixel(mid+2,y+1,fg);}
  else if(a==RING)t.drawCircle(mid,y+1,1,fg);
  else if(a==CEDILLA){t.drawLine(mid,bottom,mid+1,bottom+1,fg);t.drawLine(mid+1,bottom+1,mid-1,bottom+2,fg);}
  else if(a==SLASH)t.drawLine(mid-w/3,bottom,mid+w/3,y,fg);
}
inline void draw(TFT_eSprite& target,const String& text,int x,int y,uint8_t font,uint16_t fg,uint16_t bg){
  target.setTextSize(1);target.setTextDatum(TL_DATUM);target.setTextColor(fg,bg);
  for(size_t i=0;i<text.length();){
    uint32_t cp=next(text,i);auto latin=text_render::latin(cp);char c=base(cp);int width=advance(target,c,font);
#ifdef MESH_PILOT_ESP32_035
    if(font==2||font==3){
      const auto* g=font==3?&FreeSans9pt7bGlyphs[c-32]:&FreeSans12pt7bGlyphs[c-32];
      const uint8_t* bitmap=font==3?FreeSans9pt7bBitmaps:FreeSans12pt7bBitmaps;
      int w=pgm_read_byte(&g->width),h=pgm_read_byte(&g->height),dx=int8_t(pgm_read_byte(&g->xOffset)),dy=int8_t(pgm_read_byte(&g->yOffset));
      uint32_t offset=pgm_read_dword(&g->bitmapOffset);int top=y+(font==3?17:21)+dy;
      if(top<target.height()&&top+h>0)for(int row=0;row<h;row++){
        int run=-1;for(int col=0;col<=w;col++){
          size_t bit=size_t(row)*w+col;bool on=col<w&&(pgm_read_byte(bitmap+offset+bit/8)&(0x80>>(bit%8)));
          if(on&&run<0)run=col;if(!on&&run>=0){target.drawFastHLine(x+dx+run,top+row,col-run,fg);run=-1;}
        }
      }
      if(latin.base)accent(target,latin.accent,x+dx+w/2,top-4,top+h,w,fg);
    }else {char glyph[2]={c,0};target.drawString(glyph,x,y,2);}
#else
    char glyph[2]={c,0};target.drawString(glyph,x,y+(font==2?3:font==3?1:0),font==3?2:font);
    if((font==2||font==3)&&latin.base)accent(target,latin.accent,x+width/2,y,y+(font==3?14:16),width,fg);
#endif
    x+=width;
  }
}
}
