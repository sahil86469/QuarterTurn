#pragma once
#include "Agenda.h"
#if LV_COLOR_DEPTH != 16 || LV_COLOR_16_SWAP
#error Select 16 bit LVGL color with LV_COLOR_16_SWAP 0
#endif
static Preferences settings;
static lv_img_dsc_t pic={};
static lv_obj_t *screenImage;
static bool dirty=true;
#include "Updater.h"
#include "Dashboard.h"
static void refreshDisplay(lv_timer_t*){
 if(Frame::current.synced && time(nullptr)-Frame::current.synced>150){Frame::replaceCalendar(nullptr,time(nullptr));strcpy(Frame::statusText,"Offline - waiting for sync");dirty=true;}
 static time_t previous=-1;
 static bool connected=false;
 time_t now=time(nullptr);
 bool online=WiFi.status()==WL_CONNECTED;
 time_t tick=Frame::home||Release::visible?now/30:Frame::agenda?now/5:(Frame::weather?now/60:now);
 if(!dirty && tick==previous && online==connected)return;
 dirty=false;previous=tick;connected=online;
 if(Release::visible)Release::screen();
 else if(Frame::home)Frame::drawHome(now,online);
 else{
 Frame::drawScreen(now,online);
 if(!Frame::weather&&!Frame::agenda)Frame::label("Home",581,36,18,Frame::col[2],2);
 }
 lv_obj_invalidate(screenImage);
}
static void tapDisplay(lv_event_t*){
 auto input=lv_indev_get_act();
 if(!input)return;
 lv_point_t p;
 lv_indev_get_point(input,&p);
 if(Release::visible){Release::tap(p.x,p.y);dirty=true;refreshDisplay(nullptr);return;}
 if(Frame::home){
 bool before=Frame::night;
 Release::visible=Frame::homeTap(p.x,p.y,time(nullptr));
 if(before!=Frame::night)settings.putBool("dark",Frame::night);
 dirty=true;refreshDisplay(nullptr);return;
 }
 if(!Frame::weather&&!Frame::agenda&&p.y<74&&p.x>534&&p.x<625){Frame::home=true;dirty=true;refreshDisplay(nullptr);return;}
 if(Frame::agenda){
   if(p.y<66 && p.x<157)Frame::agenda=false;
   else if(p.y<66 && p.x>658){Frame::night=!Frame::night;settings.putBool("dark",Frame::night);Frame::loadArt();}
   else if(!Frame::calendarTap(p.x,p.y,time(nullptr)))return;
   dirty=true;refreshDisplay(nullptr);return;
 }
 if(Frame::weather && p.y<74 && p.x>580){Frame::agenda=true;dirty=true;refreshDisplay(nullptr);return;}
 if(p.y>=74)return;
 int center=Frame::weather?214:479;
 if(abs(p.x-center)<=54){
   bool dark=p.x>=center;
   if(dark==Frame::night)return;
   Frame::night=dark;
   settings.putBool("dark",dark);
 }else if(Frame::weather?p.x<150:p.x>620)Frame::weather=!Frame::weather;
 else return;
 Frame::loadArt();dirty=true;refreshDisplay(nullptr);
}
static void startDisplay(){
 Frame::fb=(uint16_t*)ps_malloc(768000);
 Frame::base=(uint16_t*)ps_malloc(768000);
 if(!Frame::fb||!Frame::base){
   auto msg=lv_label_create(lv_scr_act());
   lv_obj_set_style_text_color(msg,lv_color_white(),0);
   lv_label_set_text(msg,"Memory error: enable OPI PSRAM");
   lv_obj_center(msg);return;
 }
 settings.begin("quarter",false);
 Frame::night=settings.getBool("dark",false);
 Frame::loadArt();
 pic.header.w=800;pic.header.h=480;pic.header.cf=LV_IMG_CF_TRUE_COLOR;
 pic.data_size=768000;pic.data=(const uint8_t*)Frame::fb;
 screenImage=lv_img_create(lv_scr_act());
 lv_img_set_src(screenImage,&pic);
 lv_obj_set_pos(screenImage,0,0);
 lv_obj_add_flag(screenImage,LV_OBJ_FLAG_CLICKABLE);
 lv_obj_add_event_cb(screenImage,tapDisplay,LV_EVENT_CLICKED,nullptr);
 refreshDisplay(nullptr);
 lv_timer_create(refreshDisplay,250,nullptr);
}
static char weatherBody[4096];
static size_t weatherLen;
static esp_err_t receiveWeather(esp_http_client_event_t *e){
 if(e->event_id==HTTP_EVENT_ON_DATA && e->data_len>0){
  if(weatherLen+e->data_len>=sizeof(weatherBody))return ESP_FAIL;
  memcpy(weatherBody+weatherLen,e->data,e->data_len);
  weatherLen+=e->data_len; weatherBody[weatherLen]=0;
 }
 return ESP_OK;
}

static bool downloadCity(int i,Frame::Forecast &f){
 const char *coords[]={"17.385&longitude=78.487","51.5074&longitude=-0.1278","-33.8688&longitude=151.2093"};
 char url[300];
 snprintf(url,sizeof url,"https://api.open-meteo.com/v1/forecast?latitude=%s&timezone=auto&forecast_days=5&daily=weather_code,temperature_2m_max,temperature_2m_min",coords[i]);
 weatherLen=0;weatherBody[0]=0;
 esp_http_client_config_t cfg={};
 cfg.url=url;cfg.crt_bundle_attach=esp_crt_bundle_attach;
 cfg.timeout_ms=10000;cfg.event_handler=receiveWeather;
 auto h=esp_http_client_init(&cfg);
 if(!h)return false;
 bool ok=esp_http_client_perform(h)==ESP_OK && esp_http_client_get_status_code(h)==200;
 esp_http_client_cleanup(h);
 if(!ok)return false;
 auto root=cJSON_Parse(weatherBody);
 if(!root)return false;
 auto daily=cJSON_GetObjectItem(root,"daily");
 for(int j=0;j<5;j++){
   auto item=[&](const char *key){return cJSON_GetArrayItem(cJSON_GetObjectItem(daily,key),j);};
   auto date=item("time"),hi=item("temperature_2m_max"),lo=item("temperature_2m_min"),code=item("weather_code");
   if(!cJSON_IsString(date)||strlen(date->valuestring)!=10||!cJSON_IsNumber(hi)||!cJSON_IsNumber(lo)||!cJSON_IsNumber(code)){ok=false;break;}
   memcpy(f.day[j],date->valuestring,11);
   f.hi[j]=lround(hi->valuedouble);f.lo[j]=lround(lo->valuedouble);f.code[j]=code->valueint;
 }
 cJSON_Delete(root);
 f.fetched=time(nullptr);
 return ok;
}
// Network runs on the Arduino loop task. Only publish finished results under the LVGL lock.
static void updateForecasts(){
 static time_t due[3]={};
 for(int i=0;i<3;i++){
   time_t now=time(nullptr);
   if(now<due[i])continue;
   Frame::Forecast f={};
   bool ok=downloadCity(i,f);
   auto local=Frame::cityTime(i,f.fetched);
   char today[16];strftime(today,sizeof today,"%Y-%m-%d",&local);
   ok=ok&&!strcmp(today,f.day[0]);
   int midnight=86400-local.tm_hour*3600-local.tm_min*60-local.tm_sec;
   due[i]=time(nullptr)+(ok?(midnight<1800?midnight:1800):120);
   lvgl_port_lock(-1);
   if(ok)Frame::data[i]=f;
   Frame::failed[i]=!ok;dirty=true;
   lvgl_port_unlock();
   Serial.printf("Forecast city %d %s\n",i,ok?"updated":"retry in 2 minutes");
   break;
 }
}
