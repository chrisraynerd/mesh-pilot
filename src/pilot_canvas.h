#pragma once
// Small native-resolution bands; the UI and touch geometry remain logical.
class PilotCanvas {
  TFT_eSprite pixels;int logicalW=0,logicalH=0,origin=0;uint16_t fg=0xffff,bg=0;
  int x(int n)const{return pilot_fonts::x(n);}
  int y(int n)const{return pilot_fonts::y(origin+n)-pilot_fonts::y(origin);}
public:
  explicit PilotCanvas(TFT_eSPI* display):pixels(display){}
  void setColorDepth(int depth){pixels.setColorDepth(depth);}
  void* createSprite(int w,int h){logicalW=w;logicalH=h;return pixels.createSprite(x(w),pilot_fonts::y(h)+2);}
  void deleteSprite(){pixels.deleteSprite();}
  int width()const{return logicalW;}int height()const{return logicalH;}
  void setOrigin(int absoluteY){origin=absoluteY;}
  int nativeHeight()const{return y(logicalH);}
  TFT_eSprite& native(){return pixels;}
  void fillSprite(uint16_t colour){pixels.fillSprite(colour);}
  void setTextSize(int){}void setTextDatum(int){}
  void setTextColor(uint16_t colour,uint16_t background){fg=colour;bg=background;}
  int drawString(const String& value,int xx,int yy,uint8_t font){pilot_fonts::draw(pixels,value,x(xx),y(yy),font,fg,bg);return pilot_fonts::logicalWidth(pilot_fonts::nativeWidth(pixels,value,font));}
  void fillRect(int xx,int yy,int w,int h,uint16_t c){pixels.fillRect(x(xx),y(yy),x(xx+w)-x(xx),y(yy+h)-y(yy),c);}
  void fillRoundRect(int xx,int yy,int w,int h,int r,uint16_t c){pixels.fillRoundRect(x(xx),y(yy),x(xx+w)-x(xx),y(yy+h)-y(yy),pilot_fonts::y(r),c);}
  void drawLine(int a,int b,int c,int d,uint16_t colour){pixels.drawLine(x(a),y(b),x(c),y(d),colour);}
  void drawFastVLine(int xx,int yy,int h,uint16_t c){pixels.fillRect(x(xx),y(yy),max(1,x(xx+1)-x(xx)),y(yy+h)-y(yy),c);}
  void drawFastHLine(int xx,int yy,int w,uint16_t c){pixels.fillRect(x(xx),y(yy),x(xx+w)-x(xx),max(1,y(yy+1)-y(yy)),c);}
  void fillCircle(int xx,int yy,int r,uint16_t c){pixels.fillCircle(x(xx),y(yy),pilot_fonts::y(r),c);}
  void fillTriangle(int a,int b,int c,int d,int e,int f,uint16_t colour){pixels.fillTriangle(x(a),y(b),x(c),y(d),x(e),y(f),colour);}
};
