#pragma once
#include <TFT_eSPI.h>
#include "display_tools.h"
namespace pilot_fonts {
#ifdef MESH_PILOT_ESP32_035
inline int x(int v){return display_tools::x(v);}
inline int y(int v){return display_tools::y(v);}
inline int logicalWidth(int pixels){return (pixels*2+2)/3;}
inline int height(uint8_t font){return font==2?18:12;}
inline int nativeWidth(TFT_eSPI& target,const String& text,uint8_t font){
  if(font!=2)return target.textWidth(text,2);
  int width=0;for(size_t i=0;i<text.length();i++){uint8_t c=text[i];if(c<32||c>126)c='?';width+=pgm_read_byte(&FreeSans12pt7bGlyphs[c-32].xAdvance);}return width;
}
inline void draw(TFT_eSprite& target,const String& text,int x,int y,uint8_t font,uint16_t fg,uint16_t bg){
  target.setTextSize(1);target.setTextDatum(TL_DATUM);target.setTextColor(fg,bg);
  if(font!=2){target.drawString(text,x,y,2);return;}
  // Rasterise the library's native 24px FreeSans glyphs, never scaled pixels.
  for(size_t i=0;i<text.length();i++){
    uint8_t c=text[i];if(c<32||c>126)c='?';const auto* g=&FreeSans12pt7bGlyphs[c-32];
    int w=pgm_read_byte(&g->width),h=pgm_read_byte(&g->height),dx=int8_t(pgm_read_byte(&g->xOffset)),dy=int8_t(pgm_read_byte(&g->yOffset));
    uint32_t offset=pgm_read_dword(&g->bitmapOffset);
    if(y+18+dy<target.height()&&y+18+dy+h>0){
      for(int row=0;row<h;row++){
        int run=-1;
        for(int col=0;col<=w;col++){
          size_t bit=size_t(row)*w+col;bool on=col<w&&(pgm_read_byte(FreeSans12pt7bBitmaps+offset+bit/8)&(0x80>>(bit%8)));
          if(on&&run<0)run=col;if(!on&&run>=0){target.drawFastHLine(x+dx+run,y+18+dy+row,col-run,fg);run=-1;}
        }
      }
    }x+=pgm_read_byte(&g->xAdvance);
  }
}
#else
inline int x(int v){return v;}inline int y(int v){return v;}
inline int logicalWidth(int pixels){return pixels;}
inline int height(uint8_t font){return font==2?16:11;}
inline int nativeWidth(TFT_eSPI& target,const String& text,uint8_t font){return target.textWidth(text,font);}
inline void draw(TFT_eSprite& target,const String& text,int x,int y,uint8_t font,uint16_t fg,uint16_t bg){target.setTextSize(1);target.setTextDatum(TL_DATUM);target.setTextColor(fg,bg);target.drawString(text,x,y,font);}
#endif
}
