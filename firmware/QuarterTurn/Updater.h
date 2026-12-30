#pragma once
#include "Version.h"
#include <esp_ota_ops.h>
#include <mbedtls/pk.h>
#include <mbedtls/sha256.h>
#include <atomic>
namespace Release {
static const char *root="https://github.com/sahil86469/QuarterTurn/releases/";
static String publicKey;
static bool visible=false,busy=false,available=false;
static std::atomic<int> command{0};
static char message[72]="Ready to check GitHub";
static uint32_t build=0,bytes=0;
static uint8_t expected[32];
static int percent=-1;
static void screen(){
 using namespace Frame;
 rect(0,0,800,480,night?rgb(0x091720):rgb(0xeff4f8));
 if(!busy)label("< Clock",25,36,18,col[2]);
 label("Software update",400,53,31,ink,2);
 char s[72];snprintf(s,sizeof s,"QuarterTurn   /   Build %u",unsigned(QT_BUILD));
 label(s,400,121,23,mut,2);
 label(message,400,202,18,ink,2);
 if(percent>=0){
 rect(90,258,620,12,mut);rect(90,258,620*percent/100,12,col[2]);
 snprintf(s,sizeof s,"%d%%   Keep power connected",percent);
 label(s,400,316,18,ink,2);
 }else if(!busy){
 box(185,286,430,80,rgb(0x007568));
 label(available?"Install signed update":"Check for updates",400,326,23,0xffff,2);
 }
 label("GitHub   /   sahil86469 / QuarterTurn",400,435,15,mut,2);
}
static void tap(int x,int y){
 if(busy)return;
 if(x<175&&y<90){visible=false;available=false;return;}
 if(x>=185&&x<=615&&y>=286&&y<=366){
 busy=true;strcpy(message,available?"Downloading...":"Checking GitHub...");
 command.store(available?2:1);
 }
}
static void status(const char *s,bool ready=false,int progress=-1){
 lvgl_port_lock(-1);
 available=ready;busy=progress>=0;percent=progress;
 snprintf(message,sizeof message,"%s",s);dirty=true;lvgl_port_unlock();
}
static bool unhex(const char *str,uint8_t *out,size_t len){
 if(strlen(str)!=len*2)return false;
 for(size_t i=0;i<len;i++){
 if(!isxdigit(str[i*2])||!isxdigit(str[i*2+1]))return false;
 char v[]={str[i*2],str[i*2+1],0};out[i]=strtoul(v,nullptr,16);
 }
 return true;
}
static bool verify(cJSON *j){
 const char *hex=Frame::field(j,"sha256"),*sig=Frame::field(j,"signature");
 auto b=cJSON_GetObjectItemCaseSensitive(j,"build"),n=cJSON_GetObjectItemCaseSensitive(j,"size");
 if(!cJSON_IsNumber(b)||!cJSON_IsNumber(n)||b->valueint<1||n->valueint<1024||n->valueint>0x600000)return false;
 build=b->valueint;bytes=n->valueint;
 uint8_t der[91],signature[80],digest[32];
 size_t sz=strlen(sig)/2;
 if(sz<64||sz>sizeof signature||!unhex(sig,signature,sz)||!unhex(publicKey.c_str(),der,sizeof der)||!unhex(hex,expected,32))return false;
 char payload[132];snprintf(payload,sizeof payload,"QT43-S3-v1|%u|%u|%s",unsigned(build),unsigned(bytes),hex);
 mbedtls_pk_context pk;mbedtls_pk_init(&pk);
 bool ok=mbedtls_sha256((const unsigned char*)payload,strlen(payload),digest,0)==0&&
 mbedtls_pk_parse_public_key(&pk,der,sizeof der)==0&&
 mbedtls_pk_verify(&pk,MBEDTLS_MD_SHA256,digest,32,signature,sz)==0;
 mbedtls_pk_free(&pk);return ok;
}
struct Transfer{
 char manifest[1024];size_t count;esp_ota_handle_t handle;bool writing,failed;
 int shown;mbedtls_sha256_context hash;
};
static Transfer tx;
static esp_err_t receive(esp_http_client_event_t *e){
 if(e->event_id!=HTTP_EVENT_ON_DATA||esp_http_client_get_status_code(e->client)!=200||e->data_len<=0)return ESP_OK;
 size_t n=e->data_len;
 if(tx.failed||tx.count+n>(tx.writing?bytes:sizeof(tx.manifest)-1)){tx.failed=true;return ESP_FAIL;}
 if(tx.writing){
 if(esp_ota_write(tx.handle,e->data,n)!=ESP_OK||mbedtls_sha256_update(&tx.hash,(uint8_t*)e->data,n)!=0){tx.failed=true;return ESP_FAIL;}
 int p=(tx.count+n)*100/bytes;
 if(p>=tx.shown+2){tx.shown=p;status("Downloading verified release",false,p);}
 }else memcpy(tx.manifest+tx.count,e->data,n);
 tx.count+=n;return ESP_OK;
}
static int fetch(String url){
 esp_http_client_config_t cfg={};cfg.url=url.c_str();cfg.timeout_ms=20000;cfg.event_handler=receive;
 cfg.crt_bundle_attach=esp_crt_bundle_attach;cfg.max_redirection_count=6;cfg.buffer_size_tx=4096;cfg.buffer_size=4096;
 auto h=esp_http_client_init(&cfg);if(!h)return -1;
 esp_http_client_set_header(h,"Accept-Encoding","identity");
 esp_http_client_set_header(h,"User-Agent","QuarterTurn-S3");
 esp_err_t err=esp_http_client_perform(h);
 int http=esp_http_client_get_status_code(h);
 esp_http_client_cleanup(h);
 Serial.printf("Release HTTP %d, %s, %u bytes\n",http,esp_err_to_name(err),unsigned(tx.count));
 return err==ESP_OK&&!tx.failed?http:-1;
}
static bool poll(){
 int action=command.exchange(0);if(!action)return false;
 if(WiFi.status()!=WL_CONNECTED||time(nullptr)<1704067200){status("Wait for Wi-Fi and clock sync");return true;}
 if(publicKey.length()!=182){status("USB setup required: missing public key");return true;}
 auto part=esp_ota_get_next_update_partition(nullptr);
 if(!part||part->size!=0x600000||part==esp_ota_get_running_partition()){status("USB setup required: check partitions");return true;}
 tx={};
 if(action==1){
 int http=fetch(String(root)+"latest/download/version.json");
 if(http!=200){status(http==404?"No published release yet":"Cannot reach release - see Serial");return true;}
 auto j=cJSON_Parse(tx.manifest);bool valid=j&&verify(j);cJSON_Delete(j);
 if(!valid){status("Invalid signature or manifest");return true;}
 if(build<=QT_BUILD){status("Already up to date");return true;}
 char s[72];snprintf(s,sizeof s,"Build %u available   /   %u KB",unsigned(build),unsigned(bytes/1024));status(s,true);return true;
 }
 if(build<=QT_BUILD||bytes>part->size){status("Incompatible image");return true;}
 status("Preparing inactive slot",false,0);
 tx.writing=true;
 if(esp_ota_begin(part,bytes,&tx.handle)!=ESP_OK){status("Flash preparation failed");return true;}
 mbedtls_sha256_init(&tx.hash);uint8_t actual[32];
 bool good=mbedtls_sha256_starts(&tx.hash,0)==0&&fetch(String(root)+"download/qt-"+String(build)+"/QuarterTurn.bin")==200&&tx.count==bytes&&mbedtls_sha256_finish(&tx.hash,actual)==0&&!memcmp(expected,actual,32);
 mbedtls_sha256_free(&tx.hash);
 if(!good){esp_ota_abort(tx.handle);status("Download failed or file mismatch");return true;}
 if(esp_ota_end(tx.handle)!=ESP_OK||esp_ota_set_boot_partition(part)!=ESP_OK){status("Image rejected - current build retained");return true;}
 status("Verified - restarting",false,100);delay(1200);ESP.restart();return true;
}
}
