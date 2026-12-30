#pragma once
#include "Artwork.h"
#include <math.h>
#include <time.h>
#include <stdio.h>
#include <string.h>
namespace Frame {
struct Forecast{char day[5][11];int hi[5],lo[5],code[5];time_t fetched;};
static Forecast data[3]={};
static bool failed[3]={},night=false,weather=false;
static uint16_t *fb,*base;
static const uint16_t *art[]={art0,art1,art2,art3};
static const uint16_t *icons[]={sym00,sym01,sym02,sym03,sym04,sym05,sym06,sym10,sym11,sym12,sym13,sym14,sym15,sym16};
static unsigned rgb(int v){return ((v>>8)&0xf800)|((v>>5)&2016)|((v>>3)&31);}
static unsigned ink,mut,col[3];
static void decode(const uint16_t *src,uint16_t *dst,int width){
 int x=0;while(*src){unsigned count=*src++,v=*src++;while(count--){*dst++=v;if(++x==width){x=0;dst+=800-width;}}}
}
static void loadArt(){
 ink=rgb(night?0xf5f8f4:0x122c44);mut=rgb(night?0x9fb6c4:0x516a80);
 col[0]=rgb(night?0xffc16c:0xb8520a);col[1]=rgb(night?0x9abfff:0x355ac3);col[2]=rgb(night?0x65e4c3:0x007f78);
 decode(art[2*weather+night],base,800);
}
static void label(const char *s,int x,int y,int size,unsigned color,int align=0){
 const uint16_t *o=size==31?font31:size==23?font23:size==18?font18:font15;
 const uint16_t *p=size==31?pixels31:size==23?pixels23:size==18?pixels18:pixels15;
 int w=0;
 for(auto q=s;*q;q++)w+=p[o[*q-32]]-1;
 x-=align==1?w:align==2?w/2:0;
 for(;*s;s++){
 int k=*s-32,step=p[o[k]];
 for(int j=o[k]+1;j<o[k+1];j++){
 unsigned v=p[j]&4095,a=p[j]>>12;
 int xx=x+v%step,yy=y-23+v/step;
 if(xx<0||xx>=800||yy<0||yy>=480)continue;
 auto &b=fb[yy*800+xx];unsigned u=15-a;
 b=((((b&0xf81f)*u+(color&0xf81f)*a)/15)&0xf81f)|((((b&2016)*u+(color&2016)*a)/15)&2016);
 }
 x+=step-1;
 }
}
static void hand(int x,int y,float unit,int length,int thick,unsigned color,int tail=0){
 float angle=unit*0.104719755f,dx=sinf(angle),dy=-cosf(angle);
 for(int i=-tail;i<=length;i++){
 int a=x+lroundf(dx*i),b=y+lroundf(dy*i);
 for(int j=-thick;j<=thick;j++)for(int k=-thick;k<=thick;k++)
 if(j*j+k*k<=thick*thick)fb[(b+j)*800+a+k]=color;
 }
}
// UK summer time starts and ends at 01:00 UTC on the last Sunday of March/October.
static tm cityTime(int i,time_t now){
 tm v={};
 if(i==2){localtime_r(&now,&v);return v;}
 if(i==0)now+=19800;
 else{
 gmtime_r(&now,&v);int m=v.tm_mon+1;
 bool past=v.tm_mday-v.tm_wday>=25 && (v.tm_wday!=0||v.tm_hour>=1);
 if((m>3&&m<10)||(m==3&&past)||(m==10&&!past))now+=3600;
 }
 gmtime_r(&now,&v);return v;
}
static void dial(int x,int y,tm v,unsigned color,bool big){
 hand(x,y,5*v.tm_hour+v.tm_min/12.f,big?80:19,big?5:2,ink);
 hand(x,y,v.tm_min,big?124:30,big?3:1,color);
 if(big)hand(x,y,v.tm_sec,137,1,col[0],22);
 hand(x,y,0,0,big?7:3,color);hand(x,y,0,0,big?3:1,ink);
}
static int symbol(int c){
 if(c>=95)return 5;
 if((c>=71&&c<=77)||c==85||c==86)return 4;
 if(c>=51)return 3;
 if(c>=45)return 6;
 return c==0?0:c<=2?1:2;
}
static void render(time_t now,bool online){
 memcpy(fb,base,800*480*2);
 char s[96];bool ready=now>1704067200;
 if(!weather){
 if(!ready){label(online?"Synchronising time...":"Connecting to Wi-Fi...",28,36,23,ink);label("Waiting for time",209,450,18,mut,2);return;}
 tm v=cityTime(2,now);
 strftime(s,sizeof s,"%A, %d %B", &v);label(s,28,36,23,ink);
 if(!online)label("Offline",415,36,15,col[0],1);
 dial(209,256,v,col[2],true);
 snprintf(s,sizeof s,"%d:%02d %s",v.tm_hour%12?v.tm_hour%12:12,v.tm_min,v.tm_hour>=12?"PM":"AM");label(s,209,450,31,ink,2);
 for(int i=0;i<3;i++){
 v=cityTime(i,now);int y=143+130*i;
 dial(469,y,v,col[i],false);
 snprintf(s,sizeof s,"%d:%02d",v.tm_hour%12?v.tm_hour%12:12,v.tm_min);
 label(s,773,y-8,31,ink,1);label(v.tm_hour>=12?"PM":"AM",769,y+24,15,mut,1);
 }
 return;
 }
 const char *days[]={"Sun","Mon","Tue","Wed","Thu","Fri","Sat"};
 for(int i=0;i<3;i++){
 int x=16+258*i;auto &f=data[i];tm v=cityTime(i,now);char date[16];
 strftime(date,sizeof date,"%Y-%m-%d",&v);
 if(!ready||!f.fetched||strcmp(date,f.day[0])){
 label(!online?"Wi-Fi offline":!ready?"Syncing time":failed[i]?"Retrying...":"Loading...",x+125,260,18,mut,2);continue;
 }
 for(int j=0;j<5;j++){
 int y=190+j*61;
 label(j?days[(v.tm_wday+j)%7]:"Today",x+10,y,18,j?ink:col[i]);
 decode(icons[7*night+symbol(f.code[j])],fb+(y-24)*800+x+76,48);
 snprintf(s,sizeof s,"%d~",f.hi[j]);label(s,x+184,y,23,ink,1);
 snprintf(s,sizeof s,"%d~",f.lo[j]);label(s,x+242,y,18,mut,1);
 }
 if(failed[i]||!online||now-f.fetched>3600)label("Cached",x+240,101,15,col[0],1);
 }
 label("Weather data by Open-Meteo",400,467,15,mut,2);
}
}
