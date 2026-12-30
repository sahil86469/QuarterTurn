#pragma once
#include "ScheduleData.h"
namespace Frame {
static void rect(int x,int y,int w,int h,unsigned c){
 for(int j=y;j<y+h;j++)for(int i=x;i<x+w;i++)fb[800*j+i]=c;
}
static void timeText(int n,char *b){
 snprintf(b,16,"%d:%02d %s",(n/60)%12?(n/60)%12:12,n%60,n>=720?"PM":"AM");
}
static cJSON *eventsRoot=nullptr;
static bool expanded=false,followToday=true;
static time_t selectedDate=0,lastFetch=0;
static int firstCell=0,monthDays=0;
static bool dotted[32]={};
static time_t noon(tm v){
 v.tm_hour=12;v.tm_min=v.tm_sec=0;v.tm_isdst=-1;
 return mktime(&v);
}
static void chooseDay(time_t when,bool reset=true){
 tm d=cityTime(2,when);
 if(d.tm_year<70||d.tm_year>8099)return;
 selectedDate=noon(d);
 if(!eventsRoot)return;
 parseDay(eventsRoot,selectedDate,current);current.synced=lastFetch;
 if(reset||offset>=current.count)offset=0;
 d.tm_mday=1;
 auto start=cityTime(2,noon(d));firstCell=(start.tm_wday+6)%7;
 d.tm_mon++;d.tm_mday=0;monthDays=cityTime(2,noon(d)).tm_mday;
 char key[16];
 for(int i=1;i<=monthDays;i++){
 snprintf(key,sizeof key,"%04d-%02d-%02d",start.tm_year+1900,start.tm_mon+1,i);
 dotted[i]=false;
 for(auto p=eventsRoot->child;p;p=p->next)
 if(matchesDate(p,key,(start.tm_wday+i-1)%7)){dotted[i]=true;break;}
 }
}
// Runs only with the LVGL mutex held. The calendar owns the parsed response.
static void replaceCalendar(cJSON *incoming,time_t now){
 cJSON_Delete(eventsRoot);eventsRoot=incoming;lastFetch=now;
 if(!incoming){memset(&current,0,sizeof current);offset=0;return;}
 chooseDay(followToday||!selectedDate?now:selectedDate,false);
}
static bool calendarTap(int x,int y,time_t now){
 if(!eventsRoot)return false;
 if(y<66){
 if(x>=160&&x<295){followToday=true;chooseDay(now);}
 else if(x>=490&&x<=658)expanded=!expanded;
 else return false;
 return true;
 }
 int left=expanded?12:356;
 tm d=cityTime(2,selectedDate);
 if(y<137){
 if(x<left&&!expanded){
 if(x<78)d.tm_mon--;else if(x>275)d.tm_mon++;else return false;
 d.tm_mday=1;
 }else if(x<left+70)d.tm_mday--;
 else if(x>=718)d.tm_mday++;
 else return false;
 }else if(!expanded&&x>=16&&x<345&&y>=172&&y<460){
 int day=1+(y-172)/48*7+(x-16)/47-firstCell;
 if(day<1||day>monthDays)return false;
 d.tm_mday=day;
 }else if(x>=left&&y>=418){
 if(x<left+146&&offset>0)offset--;
 else if(x>=660&&offset+4<current.count)offset++;
 else return false;
 return true;
 }else return false;
 followToday=false;chooseDay(noon(d));return true;
}
static void box(int x,int y,int w,int h,unsigned c){
 rect(x+6,y,w-12,h,c);rect(x,y+6,w,h-12,c);
 for(int i=1;i<6;i++){int a=i<2?3:i<4?2:1;rect(x+a,y+i,w-2*a,1,c);rect(x+a,y+h-i-1,w-2*a,1,c);}
}
static void agendaScreen(time_t now){
 unsigned bg=rgb(night?0x091720:0xeff4f8),card=rgb(night?0x142a36:0xffffff);
 unsigned tint=rgb(night?0x1b4143:0xd9f3ed),green=rgb(0x007568);
 rect(0,0,800,480,bg);
 label("< Weather",18,33,18,col[2]);
 label("Schedule",392,33,23,ink,2);
 label(night?"Light mode":"Dark mode",782,33,18,col[2],1);
 tm v=cityTime(2,now);char b[64];
 if(now<=1704067200){label("Waiting for Wi-Fi and Sydney time",400,236,23,mut,2);return;}
 strftime(b,sizeof b,"%a, %d %b   %H:%M   Sydney",&v);
 label(b,26,90,18,mut);
 if(!current.synced||now-current.synced>150){
 if(device[0]){
 label("Pair your display",400,172,31,ink,2);
 label("Open Displays in the QuarterTurn planner",400,227,18,mut,2);
 label(device,400,288,23,col[2],2);
 label("Enter this ID exactly as shown",400,339,18,mut,2);
 }else label(current.synced?"Reconnecting...":statusText,400,240,18,ink,2);
 return;
 }
 if(followToday&&noon(v)!=selectedDate)chooseDay(now);
 tm d=cityTime(2,selectedDate);
 bool today=noon(v)==selectedDate;
 box(164,10,114,46,card);label("Today",221,33,18,col[2],2);
 box(503,10,144,46,tint);label(expanded?"Split view":"Maximize",575,33,18,col[2],2);
 if(!expanded){
 box(10,70,340,400,card);
 label("<",42,103,23,col[2],2);label(">",318,103,23,col[2],2);
 strftime(b,sizeof b,"%B %Y",&d);label(b,180,103,18,ink,2);
 const char *days[]={"Mo","Tu","We","Th","Fr","Sa","Su"};
 for(int i=0;i<7;i++)label(days[i],39+47*i,151,15,mut,2);
 for(int i=1;i<=monthDays;i++){
 int pos=firstCell+i-1,x=39+47*(pos%7),y=196+48*(pos/7);
 bool sel=i==d.tm_mday;
 if(sel)box(x-21,y-22,42,44,green);
 else if(v.tm_year==d.tm_year&&v.tm_mon==d.tm_mon&&v.tm_mday==i)box(x-21,y-22,42,44,tint);
 snprintf(b,sizeof b,"%d",i);label(b,x,y-2,18,sel?0xffff:ink,2);
 if(dotted[i])rect(x-3,y+12,6,4,sel?0xffff:col[2]);
 }
 }
 int l=expanded?10:360,mid=(790+l)/2;
 box(l,70,790-l,63,card);
 label("<",l+32,101,23,col[2],2);label(">",758,101,23,col[2],2);
 strftime(b,sizeof b,expanded?"%A, %d %B %Y":"%a, %d %b %Y",&d);
 label(b,mid,101,expanded?31:23,ink,2);
 int t=v.tm_hour*60+v.tm_min;
 if(!current.count)label("No events scheduled",mid,269,23,mut,2);
 for(int j=0;j<4&&offset+j<current.count;j++){
 auto &e=current.rows[offset+j];int y=142+69*j;
 bool live=today&&!e.done&&e.start<=t&&t<e.end;
 unsigned accent=e.done?mut:live?col[2]:col[1];
 box(l,y,790-l,63,live?tint:card);rect(l+8,y+11,4,41,accent);
 timeText(e.start,b);label(b,l+22,y+20,18,ink);
 timeText(e.end,b);label(b,l+22,y+44,15,mut);
 int tx=l+(expanded?145:124);
 char title[24];cleanText(title,expanded?24:17,e.title);
 label(title,tx,y+20,18,e.done?mut:ink);
 label(e.category,tx,y+44,15,mut);
 if(live)snprintf(b,sizeof b,"%dm left",e.end-t);
 else strcpy(b,e.done?"Done":selectedDate<noon(v)||(today&&t>=e.end)?"Ended":"Upcoming");
 label(b,773,expanded?y+32:y+44,15,accent,1);
 }
 label("< Earlier",l+10,446,15,offset?col[2]:mut);
 snprintf(b,sizeof b,"%d%s  |  Synced",current.count,current.truncated?"+":"");
 label(b,mid,446,15,col[2],2);
 label("Later >",780,446,15,offset+4<current.count?col[2]:mut,1);
}
static void drawScreen(time_t now,bool online){
 if(agenda){agendaScreen(now);return;}
 render(now,online);
 if(weather){
 rect(565,0,235,68,rgb(night?0x091720:0xeff4f8));
 label("Schedule >",778,34,23,col[2],1);
 }
}
}
