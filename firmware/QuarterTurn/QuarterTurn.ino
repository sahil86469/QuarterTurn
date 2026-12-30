// Replace the main .ino contents in a COPY of Waveshare 09_lvgl_v8_demo.
// Keep the vendor's port and board configuration files in the same folder.
#include <Arduino.h>
#include <esp_display_panel.hpp>
#include <lvgl.h>
#include "lvgl_v8_port.h"
#include <WiFi.h>
using namespace esp_panel::drivers;
using namespace esp_panel::board;


#include <time.h>
#include <esp_http_client.h>
#include <esp_crt_bundle.h>
#include <cJSON.h>
#include <Preferences.h>
#if __has_include("Provision.h")
#include "Provision.h"
#endif
#include "FrameUI.h"
#include "WeatherFeed.h"
#include "FirebaseFeed.h"

void setup() {
    Serial.begin(115200);
    Board *board=new Board();
    board->init();
#if LVGL_PORT_AVOID_TEARING_MODE
    auto lcd=board->getLCD();
    lcd->configFrameBufferNumber(LVGL_PORT_DISP_BUFFER_NUM);
#if ESP_PANEL_DRIVERS_BUS_ENABLE_RGB && CONFIG_IDF_TARGET_ESP32S3
    auto lcd_bus=lcd->getBus();
    if(lcd_bus->getBasicAttributes().type==ESP_PANEL_BUS_TYPE_RGB) {
        static_cast<BusRGB *>(lcd_bus)->configRGB_BounceBufferSize(lcd->getFrameWidth()*10);
    }
#endif
#endif
    if(!board->begin()) {
        Serial.println("Board initialization failed");
        while(true) delay(1000);
    }
    lvgl_port_init(board->getLCD(),board->getTouch());
    lvgl_port_lock(-1);
    lv_obj_set_style_bg_color(lv_scr_act(),lv_color_hex(0x081B29),0);
    lv_obj_clear_flag(lv_scr_act(),LV_OBJ_FLAG_SCROLLABLE);

    startDisplay();
    lvgl_port_unlock();
    WiFi.mode(WIFI_STA);
    WiFi.setAutoReconnect(true);
    Preferences boot;
    if(!boot.begin("qtboot",false)){Serial.println("NVS init failed");return;}
#ifdef QT_FIRST_INSTALL
    boot.putString("ssid",QT_SSID);
    boot.putString("password",QT_PASSWORD);
    boot.putString("pub",QT_PUBLIC);
#endif
    Release::publicKey=boot.getString("pub","");
    String network=boot.getString("ssid",""),pass=boot.getString("password","");
    boot.end();
    if(network.isEmpty()){Serial.println("Missing Provision.h - USB setup required");return;}
    WiFi.begin(network.c_str(),pass.c_str());
    configTzTime("AEST-10AEDT,M10.1.0/2,M4.1.0/3","pool.ntp.org","time.google.com","time.cloudflare.com");
}
void loop(){
    if(Release::poll())return;
    static uint32_t lastRetry=0;
    if(WiFi.status()!=WL_CONNECTED){
        if(millis()-lastRetry>=30000){lastRetry=millis();WiFi.reconnect();}
    }else if(time(nullptr)>1704067200){syncAgenda();updateForecasts();}
    delay(500);
}

