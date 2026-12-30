#pragma once
namespace Frame {
struct Event{int start,end;char title[24],category[16];bool done;};
struct AgendaData{Event rows[40];int count;bool truncated;char day[11];time_t synced;};
static AgendaData current={};
static char device[32]={},statusText[64]="Connecting to Firebase...";
static int offset=0;
static bool agenda=false;
static const char *field(cJSON *item,const char *key){
 auto p=cJSON_GetObjectItemCaseSensitive(item,key);
 return cJSON_IsString(p)?p->valuestring:"";
}
static int minutesOf(const char *s){
 if(strlen(s)!=5||s[2]!=':')return -1;
 for(int i=0;i<5;i++)if(i!=2&&(s[i]<'0'||s[i]>'9'))return -1;
 int h=atoi(s),m=atoi(s+3);return h<24&&m<60?60*h+m:-1;
}
static void cleanText(char *out,int n,const char *s){
 int k=0;
 for(;*s&&k<n-1;s++){
 unsigned char a=*s;
 if((a&192)==128)continue;
 out[k++]=(a>=32&&a<126)?a:'?';
 }
 if(*s&&k>=3)out[k-3]=out[k-2]=out[k-1]='.';
 out[k]=0;
}
static bool occurs(const char *day,const char *today,int weekday,bool weekly){
 if(!strcmp(day,today))return true;
 if(!weekly||strlen(day)!=10||strcmp(day,today)>0)return false;
 int y,m,d;if(sscanf(day,"%4d-%2d-%2d",&y,&m,&d)!=3||y<1900||m<1||m>12||d<1||d>31)return false;
 const int delta[]={0,3,2,5,0,3,5,1,4,6,2,4};
 if(m<3)y--;
 return (y+y/4-y/100+y/400+delta[m-1]+d)%7==weekday;
}
static bool matchesDate(cJSON *p,const char *day,int weekday){
 const char *first=field(p,"day"),*last=field(p,"until");
 if(strlen(first)!=10||strcmp(first,day)>0||(*last&&strcmp(day,last)>0))return false;
 if(!strcmp(field(p,"repeat"),"weekly"))return occurs(first,day,weekday,true);
 return *last||!strcmp(first,day);
}
static bool parseDay(cJSON *root,time_t now,AgendaData &out){
 if(!cJSON_IsObject(root)&&!cJSON_IsNull(root))return false;
 memset(&out,0,sizeof out);out.synced=now;
 auto local=cityTime(2,now);strftime(out.day,sizeof out.day,"%Y-%m-%d",&local);
 for(auto p=root->child;p;p=p->next){
 if(!matchesDate(p,out.day,local.tm_wday))continue;
 Event e={};e.start=minutesOf(field(p,"start"));e.end=minutesOf(field(p,"end"));
 if(e.start<0||e.end<=e.start)continue;
 cleanText(e.title,sizeof e.title,field(p,"name"));
 cleanText(e.category,sizeof e.category,field(p,"category"));
 e.done=cJSON_IsTrue(cJSON_GetObjectItemCaseSensitive(cJSON_GetObjectItemCaseSensitive(p,"done"),out.day));
 int pos=out.count;
 if(pos==40)out.truncated=true;else out.count++;
 while(pos>0&&out.rows[pos-1].start>e.start){
 if(pos<40)out.rows[pos]=out.rows[pos-1];pos--;
 }
 if(pos<40)out.rows[pos]=e;
 }
 return true;
}
}
