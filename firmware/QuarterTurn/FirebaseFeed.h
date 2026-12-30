#pragma once
// Public web app ID configuration. Device credentials stay in NVS.
namespace Cloud {
static const char *apiKey="AIzaSyD4BMplSs0qdA5GqJQGcAYznT-ppf5Lxzo";
static const char *db="https://quarterturn-322a6-default-rtdb.asia-southeast1.firebasedatabase.app/";
static String token,uid,owner;
static time_t renew=0,due=0;

static char *body=nullptr;
static size_t used;
static bool tooLarge;
static int result;
static esp_err_t receive(esp_http_client_event_t *ev){
 if(ev->event_id==HTTP_EVENT_ON_DATA&&ev->data_len>0){
  if(used+ev->data_len>=65536){tooLarge=true;return ESP_FAIL;}
  memcpy(body+used,ev->data,ev->data_len);used+=ev->data_len;body[used]=0;
 }
 return ESP_OK;
}
static cJSON *request(const String &url,const String &post="",bool form=false){
 used=0;tooLarge=false;result=0;body[0]=0;
 esp_http_client_config_t cfg={};cfg.url=url.c_str();cfg.crt_bundle_attach=esp_crt_bundle_attach;
 cfg.event_handler=receive;cfg.timeout_ms=10000;cfg.buffer_size_tx=4096;cfg.disable_auto_redirect=true;
 auto client=esp_http_client_init(&cfg);if(!client)return nullptr;
 if(post.length()){
  esp_http_client_set_method(client,HTTP_METHOD_POST);
  esp_http_client_set_header(client,"Content-Type",form?"application/x-www-form-urlencoded":"application/json");
  esp_http_client_set_post_field(client,post.c_str(),post.length());
 }
 if(esp_http_client_perform(client)==ESP_OK)result=esp_http_client_get_status_code(client);
 esp_http_client_cleanup(client);
 cJSON *json=result==200&&!tooLarge?cJSON_Parse(body):nullptr;
 memset(body,0,used);
 return json;
}
static String encode(const String &value){
 String out;char hex[4];
 for(size_t i=0;i<value.length();i++){
 unsigned char c=value[i];
 if(isalnum(c)||c=='-'||c=='_'||c=='.')out+=char(c);
 else{snprintf(hex,sizeof hex,"%%%02X",c);out+=hex;}
 }
 return out;
}
static bool signIn(){
 String old=settings.getString("refresh","");
 bool refresh=old.length()>0;
 cJSON *j=refresh?request(String("https://securetoken.googleapis.com/v1/token?key=")+apiKey,String("grant_type=refresh_token&refresh_token=")+encode(old),true)
 :request(String("https://identitytoolkit.googleapis.com/v1/accounts:signUp?key=")+apiKey,"{\"returnSecureToken\":true}");
 if(!j)return false;
 String id=Frame::field(j,refresh?"user_id":"localId");
 String access=Frame::field(j,refresh?"id_token":"idToken");
 String nextToken=Frame::field(j,refresh?"refresh_token":"refreshToken");
 cJSON_Delete(j);
 if(id.length()!=28||!access.length()||!nextToken.length())return false;
 if(nextToken!=old&&!settings.putString("refresh",nextToken))return false;
 uid=id;token=access;renew=time(nullptr)+3000;owner="";
 return true;
}
static void publishState(const char *msg,bool pairing=false,cJSON *incoming=nullptr){
 lvgl_port_lock(-1);
 Frame::replaceCalendar(incoming,time(nullptr));
 snprintf(Frame::statusText,sizeof Frame::statusText,"%s",msg);
 snprintf(Frame::device,sizeof Frame::device,"%s",pairing?uid.c_str():"");
 dirty=true;lvgl_port_unlock();
}
static void errorState(){
 Serial.printf("Planner HTTP status %d\n",result);
 if(result==401||result==403){owner="";renew=0;}
 publishState(tooLarge?"Schedule over 64 KB":result==400?"Device login failed - check account":result==401||result==403?"Access changed - checking pairing":"Schedule unavailable - retrying");
}
static void update(){
 time_t now=time(nullptr);if(now<due)return;
 due=now+20;
 if(!body)body=(char*)ps_malloc(65536);
 if(!body){publishState("Check OPI PSRAM");return;}
 if(now>=renew&&!signIn()){errorState();due=time(nullptr)+60;return;}
 if(!owner.length()){
 auto map=request(String(db)+"devices/"+uid+".json?auth="+token);
 if(!map){errorState();return;}
 if(cJSON_IsString(map))owner=map->valuestring;
 cJSON_Delete(map);
 if(!owner.length()){publishState("",true);due=time(nullptr)+15;return;}
 }
 auto events=request(String(db)+"users/"+owner+"/events.json?auth="+token);
 if(!events){errorState();return;}
 if(!cJSON_IsObject(events)&&!cJSON_IsNull(events)){cJSON_Delete(events);publishState("Invalid schedule");return;}
 publishState("SYNCED",false,events);
 now=time(nullptr);auto v=Frame::cityTime(2,now);
 int left=86400-v.tm_hour*3600-v.tm_min*60-v.tm_sec;
 due=now+(left<60?left:60);
}
}
static void syncAgenda(){Cloud::update();}
