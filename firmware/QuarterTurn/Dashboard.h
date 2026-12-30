#pragma once
namespace Frame {
struct Highlight{int day,start;bool critical;char title[25];};
static Highlight highlights[64];
static int total=0,top=0;
static bool home=true,full=false;
static time_t computedFor=0,fetchedAt=0;
static void collect(time_t now){
 tm d=cityTime(2,now);
 time_t day=noon(d);
 if(computedFor==day&&fetchedAt==lastFetch&&eventsRoot)return;
 computedFor=day;fetchedAt=lastFetch;total=0;top=0;
 if(!eventsRoot)return;
 auto end=d;end.tm_mon++;end.tm_mday=0;int days=cityTime(2,noon(end)).tm_mday;
 for(auto p=eventsRoot->child;p;p=p->next){
 const char *priority=field(p,"priority");
 bool critical=!strcmp(priority,"critical");
 if((!critical&&strcmp(priority,"important"))||!strcmp(field(p,"source"),"google"))continue;
 for(int i=d.tm_mday;i<=days;i++){
 char key[16];snprintf(key,sizeof key,"%04d-%02d-%02d",d.tm_year+1900,d.tm_mon+1,i);
 if(!matchesDate(p,key,(d.tm_wday+i-d.tm_mday)%7))continue;
 if(cJSON_IsTrue(cJSON_GetObjectItemCaseSensitive(cJSON_GetObjectItemCaseSensitive(p,"done"),key)))continue;
 int t=minutesOf(field(p,"start"));if(t<0)break;
 int pos=total;
 while(pos>0&&(highlights[pos-1].day>i||(highlights[pos-1].day==i&&highlights[pos-1].start>t))){
 if(pos<64)highlights[pos]=highlights[pos-1];pos--;
 }
 if(pos<64){
 auto &item=highlights[pos];item.day=i;item.start=t;item.critical=critical;
 cleanText(item.title,sizeof item.title,field(p,"name"));if(total<64)total++;
 }
 break;
 }
 }
}
static void showDay(time_t now,int day){
 tm d=cityTime(2,now);followToday=day==d.tm_mday;d.tm_mday=day;
 if(eventsRoot)chooseDay(noon(d));
 home=full=false;agenda=weather=true;expanded=false;loadArt();
}
static void drawHome(time_t now,bool online){
 tm d=cityTime(2,now);bool ready=now>1704067200;
 collect(now);char b[80];
 unsigned card=rgb(night?0x172b38:0xffffff);
 rect(0,0,800,480,rgb(night?0x0b1923:0xeef3f5));
 label("QuarterTurn",22,34,23,col[2]);
 strftime(b,sizeof b,full?"%B highlights":"%A, %d %B",&d);
 label(ready?b:online?"Syncing time":"Connecting...",400,34,23,ink,2);
 label(night?"Light":"Dark",720,34,18,col[2],2);
 if(!full){
 box(18,67,336,157,rgb(0x12485a));
 label("SYDNEY",40,101,18,rgb(0xabeadf));
 timeText(d.tm_hour*60+d.tm_min,b);
 label(ready?b:"--:--",40,157,31,0xffff);
 label(online?"Wi-Fi connected":"Offline",40,197,15,0xffff);
 for(int y=-26;y<=26;y++){int r=sqrt(676-y*y);rect(295-r,125+y,2*r+1,1,rgb(0xffca73));}
 box(18,235,336,70,card);
 auto &w=data[2];char dateKey[16];strftime(dateKey,sizeof dateKey,"%Y-%m-%d",&d);
 if(ready&&w.fetched&&!strcmp(dateKey,w.day[0])){
 decode(icons[7*night+symbol(w.code[0])],fb+245*800+38,48);
 snprintf(b,sizeof b,"High %d~   Low %d~",w.hi[0],w.lo[0]);label(b,103,270,18,ink);
 }else label("Weather >",40,270,18,ink);
 box(18,316,336,89,card);label("UP NEXT",39,340,15,col[2]);
 static AgendaData todayRows;
 if(eventsRoot)parseDay(eventsRoot,now,todayRows);
 const char *next=eventsRoot?"No more events today":"Open schedule to pair";
 for(int i=0;eventsRoot&&i<todayRows.count;i++){
 auto &e=todayRows.rows[i];if(!e.done&&e.start>=d.tm_hour*60+d.tm_min){next=e.title;timeText(e.start,b);label(b,333,340,15,mut,1);break;}
 }
 cleanText(b,20,next);label(b,39,377,18,ink);
 box(366,67,416,338,card);label("Highlights",387,98,23,ink);label("See all >",763,98,18,col[2],1);
 }
 int left=full?18:366,num=full?5:4;
 if(full)box(18,67,764,338,card);
 if(!total)label(eventsRoot?"No upcoming priorities":"Open Calendar for sync",full?400:574,245,18,mut,2);
 for(int i=0;i<num&&i+top<total;i++){
 auto &h=highlights[top+i];int y=(full?100:163)+i*67;
 unsigned color=h.critical?rgb(night?0xff99a6:0xb32946):col[0];
 snprintf(b,sizeof b,"%02d",h.day);label(b,left+21,y,23,color);
 char title[25];cleanText(title,full?25:15,h.title);label(title,left+74,y-11,18,ink);
 label(h.critical?"Critical":"Important",left+74,y+13,15,color);
 if(full){timeText(h.start,b);label(b,530,y,18,mut);}
 int days=h.day-d.tm_mday;snprintf(b,sizeof b,days==0?"Today":days==1?"Tomorrow":"%d days",days);
 label(b,764,y,15,mut,1);
 }
 if(full){label("< Home",32,444,18,col[2]);label("Earlier",340,444,18,top?col[2]:mut);label("Later >",660,444,18,top+5<total?col[2]:mut);}
 else{
 const char* labels[]={"Clocks","Weather","Calendar","Updates"};
 for(int i=0;i<4;i++)label(labels[i],100+200*i,444,18,col[2],2);
 }
}
static bool homeTap(int x,int y,time_t now){
 if(y<66){if(x>641){night=!night;loadArt();}return false;}
 if(full){
 if(y>=405){if(x<245){full=false;top=0;}else if(x<540&&top)top--;else if(x>=540&&top+5<total)top++;return false;}
 }else{
 if(y>=405){
 if(x>=600)return true;
 if(x>=400)showDay(now,cityTime(2,now).tm_mday);
 else{home=false;weather=x>=200;agenda=false;loadArt();}
 return false;
 }
 if(x<360){
 if(y>=311)showDay(now,cityTime(2,now).tm_mday);
 else{home=false;weather=y>=230;agenda=false;loadArt();}
 return false;
 }
 if(y<130){full=true;return false;}
 }
 int slot=top+(y-(full?67:130))/67;
 if(slot<total)showDay(now,highlights[slot].day);
 return false;
}
}
