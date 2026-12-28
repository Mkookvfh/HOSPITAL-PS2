#include "gfx.h"
#include "profiler.h"
#include "thai_font.h"

static unsigned int utf8_next(const unsigned char **p){
 unsigned int c=*(*p)++;
 if(c<0x80)return c;
 if((c&0xe0)==0xc0){unsigned int a=*(*p)++;return ((c&0x1f)<<6)|(a&0x3f);}
 if((c&0xf0)==0xe0){unsigned int a=*(*p)++,b=*(*p)++;return ((c&0x0f)<<12)|((a&0x3f)<<6)|(b&0x3f);}
 if((c&0xf8)==0xf0){unsigned int a=*(*p)++,b=*(*p)++,d=*(*p)++;return ((c&7)<<18)|((a&0x3f)<<12)|((b&0x3f)<<6)|(d&0x3f);}
 return '?';
}
static int thai_mark(unsigned int cp){return cp==0x0e31||(cp>=0x0e34&&cp<=0x0e3a)||(cp>=0x0e47&&cp<=0x0e4e);}
static void draw_glyph(GSGLOBAL *g,int x,int y,unsigned int cp,int scale,int z,u64 color){
 if(cp<THAI_FONT_FIRST||cp>THAI_FONT_LAST)cp='?';
 const unsigned short *rows=thai_glyphs[cp-THAI_FONT_FIRST];
 for(int r=0;r<12;r++){
  int k=0;
  while(k<10){
   while(k<10&&!(rows[r]&(1<<(9-k))))k++;
   if(k>=10)break;
   int start=k;
   while(k<10&&(rows[r]&(1<<(9-k))))k++;
   profiler_draw_call_add(1);gsKit_prim_sprite(g,x+start*scale,y+r*scale,x+k*scale,y+(r+1)*scale,z,color);
  }
 }
}
void label(GSGLOBAL *g,int x,int y,const char *s,int scale,int z,u64 c){
 if(scale>1)scale=1;
 const unsigned char *p=(const unsigned char*)s;
 int origin=x,last_x=x;
 while(*p){
  unsigned int cp=utf8_next(&p);
  if(cp=='\n'){x=origin;y+=14*scale;last_x=x;continue;}
  if(cp==0x0e33){ /* sara am: its ring sits over the previous consonant */
   draw_glyph(g,last_x,y,0x0e4d,scale,z,c);cp=0x0e32;
  }
  if(thai_mark(cp))draw_glyph(g,last_x,y,cp,scale,z,c);
  /* Latin letters and digits are narrower than the Thai cells. */
  else{draw_glyph(g,x,y,cp,scale,z,c);last_x=x;x+=(cp>32&&cp<127?7:11)*scale;}
 }
}
void number(GSGLOBAL *g,int x,int y,int n,int scale,u64 c){
 if(scale>1)scale=1;
 char s[12];int i=0;if(n<0)n=0;
 do{s[i++]='0'+n%10;n/=10;}while(n&&i<10);
 for(int j=0;j<i/2;j++){char t=s[j];s[j]=s[i-1-j];s[i-1-j]=t;}
 s[i]=0;label(g,x,y,s,scale,Z_HUD,c);
}
