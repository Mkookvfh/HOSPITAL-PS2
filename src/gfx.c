#include "gfx.h"

static const unsigned short font[]={
 0x7b6f,0x2492,0x73e7,0x73cf,0x5bc9,0x79cf,0x79ef,0x7249,0x7bef,0x7bcf,
 0x2bed,0x6bae,0x7927,0x6b6e,0x79e7,0x79e4,0x796f,0x5bed,0x7497,0x124e,
 0x5bad,0x4927,0x5fed,0x6b6d,0x7b6f,0x7be4,0x7b7b,0x7bad,0x79cf,0x7492,
 0x5b6f,0x5b6a,0x5bfd,0x5aad,0x5a92,0x72a7,
 0x05d0, /* + */
 0x0002,0x12a4,0x0410,0x01c0,0x3c9e,0x0014 /* . / : - $ , */};

static int glyph(char c){
 static const char marks[]="+./:-$,";
 if(c>='0'&&c<='9')return c-'0';
 if(c>='a'&&c<='z')c-='a'-'A';
 if(c>='A'&&c<='Z')return c-'A'+10;
 for(int i=0;marks[i];i++)if(marks[i]==c)return 36+i;
 return -1;
}

void label(GSGLOBAL *g,int x,int y,const char *s,int scale,int z,u64 c){
 for(;*s;s++,x+=4*scale){
  int n=glyph(*s);
  if(n<0)continue;
  unsigned short bits=font[n];
  for(int r=0;r<5;r++)for(int k=0;k<3;k++)
   if(bits & (1<<(14-r*3-k)))
    gsKit_prim_sprite(g,x+k*scale,y+r*scale,x+(k+1)*scale,y+(r+1)*scale,z,c);
 }
}
void number(GSGLOBAL *g,int x,int y,int n,int scale,u64 c){
 char s[12];
 int i=0;
 if(n<0)n=0;
 do{s[i++]='0'+n%10;n/=10;}while(n && i<10);
 for(int j=0;j<i/2;j++){char t=s[j];s[j]=s[i-1-j];s[i-1-j]=t;}
 s[i]=0;
 label(g,x,y,s,scale,Z_HUD,c);
}
