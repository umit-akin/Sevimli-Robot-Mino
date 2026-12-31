#pragma once
// Optional outbound-only Wi-Fi services. Private TLS trust anchors are supplied in net_secrets.h.
// Network IO runs in a low-priority task; no servo, OLED, profile or BLE work in callbacks.
#include <Arduino.h>
#include <WiFi.h>
#include <WiFiClientSecure.h>
#include <HTTPClient.h>
#include <PubSubClient.h>
#include <ArduinoJson.h>
#include <freertos/FreeRTOS.h>
#include <freertos/task.h>
#include <atomic>
#include <mutex>
#include <time.h>
#include "net_config.h"
class OnlineServices {
  std::mutex mutex;
  std::atomic<bool> ready{false},checkRequested{true};
  char id[13]={},snapshotText[24]={},newTag[16]={},lastTag[16]={};
  bool newNotice=false,aiPending=false,aiResult=false;
  char aiQuestion[112]={},aiAction[12]={};unsigned aiLevel=0;
  uint32_t lastAI=0,aiGeneration=0;bool aiUsed=false;
  WiFiClientSecure mqttTls;
  PubSubClient mqtt{mqttTls};
  uint32_t lastConnect=0,lastPublish=0,lastCheck=0;
  bool initialized=false,checked=false,timeStarted=false;
  static constexpr uint32_t INTERVAL=6u*60u*60u*1000u;
  static bool version(const char* text,unsigned& v){
    if(!text)return false;if(*text=='v')++text;
    unsigned a,b,c;char extra;
    if(sscanf(text,"%u.%u.%u%c",&a,&b,&c,&extra)!=3||a>99||b>999||c>999)return false;
    v=a*1000000u+b*1000u+c;return true;
  }
  bool mqttConfigured()const{return strlen(MINO_MQTT_HOST)>0&&MINO_MQTT_PORT>0&&strlen(MINO_MQTT_USER)>0&&strlen(MINO_MQTT_PASSWORD)>0&&strlen(MINO_MQTT_CA)>0;}
  void topic(char* dest,size_t n,const char* suffix){snprintf(dest,n,"mino/%s/%s",id,suffix);}
  void disconnectMqtt(){
    if(mqtt.connected()){char t[64];topic(t,sizeof(t),"availability");mqtt.publish(t,"offline",true);mqtt.disconnect();}
    mqttTls.stop();
  }
  void discovery(){
    const char* const names[]={"Tokluk","Bag","Enerji","Uyku"};
    const char* const fields[]={"food","bond","energy","sleep"};
    char stateTopic[64],avail[64],configTopic[100],payload[512];
    topic(stateTopic,sizeof(stateTopic),"state");topic(avail,sizeof(avail),"availability");
    for(unsigned i=0;i<4;i++){
      snprintf(configTopic,sizeof(configTopic),"homeassistant/sensor/mino_%s/%s/config",id,fields[i]);
      snprintf(payload,sizeof(payload),"{\"name\":\"%s\",\"unique_id\":\"mino_%s_%s\",\"state_topic\":\"%s\",\"availability_topic\":\"%s\",\"value_template\":\"{{ value_json.%s }}\",\"device\":{\"identifiers\":[\"mino_%s\"],\"name\":\"Mino %s\",\"manufacturer\":\"Mino\",\"sw_version\":\"%s\"}}",names[i],id,fields[i],stateTopic,avail,fields[i],id,id,MINO_FW_VERSION);
      mqtt.publish(configTopic,payload,true);
    }
    mqtt.publish(avail,"online",true);
  }
  void publishState(){
    char local[24];{std::lock_guard<std::mutex> lock(mutex);memcpy(local,snapshotText,sizeof(local));}
    unsigned food,bond,energy,sleep;if(sscanf(local,"F%3uB%3uE%3uS%1u",&food,&bond,&energy,&sleep)!=4)return;
    char t[64],payload[96];topic(t,sizeof(t),"state");snprintf(payload,sizeof(payload),"{\"food\":%u,\"bond\":%u,\"energy\":%u,\"sleep\":%u}",food,bond,energy,sleep);
    mqtt.publish(t,payload,true);
  }
  void checkGithub(){
    // No firmware bytes downloaded or flashed: only HTTPS release metadata.
    if(strlen(MINO_GITHUB_CA)==0||ESP.getFreeHeap()<50000)return;
    WiFiClientSecure tls;tls.setCACert(MINO_GITHUB_CA);tls.setHandshakeTimeout(4);
    HTTPClient http;http.setConnectTimeout(3500);http.setTimeout(4500);http.useHTTP10(true);
    if(!http.begin(tls,"https://api.github.com/repos/umit-akin/Sevimli-Robot-Mino/releases?per_page=5"))return;
    http.addHeader("Accept","application/vnd.github+json");http.addHeader("User-Agent","Mino-Firmware");
    int status=http.GET();int size=http.getSize();
    if(status==200&&(size<0||size<131072)){
      JsonDocument filter,doc;filter[0]["tag_name"]=true;filter[0]["draft"]=true;filter[0]["assets"][0]["name"]=true;
      auto error=deserializeJson(doc,http.getStream(),DeserializationOption::Filter(filter),DeserializationOption::NestingLimit(12));
      if(!error){
        unsigned best=0,installed=0;version(MINO_FW_VERSION,installed);char candidate[16]={};
        JsonArray releases=doc.as<JsonArray>();
        for(JsonObject release:releases){
          const char* tag=release["tag_name"]|"";
          unsigned n=0;if((release["draft"]|true)||!version(tag,n)||n<=installed||n<=best||strlen(tag)>=sizeof(candidate))continue;
          bool fw=false;JsonArray assets=release["assets"].as<JsonArray>();for(JsonObject asset:assets){const char* name=asset["name"]|"";if(strstr(name,"ESP32")||strstr(name,"firmware")||(!strncmp(name,"Mino-C3-",8)&&strstr(name,"-ota-")&&strstr(name,".mino"))){fw=true;break;}}
          if(fw){best=n;strncpy(candidate,tag,sizeof(candidate)-1);}
        }
        if(best){std::lock_guard<std::mutex> lock(mutex);if(strcmp(lastTag,candidate)){strcpy(lastTag,candidate);strcpy(newTag,candidate);newNotice=true;}}
      }
    }
    http.end();
  }
  bool aiConfigured()const{return !strncmp(MINO_AI_URL,"https://",8)&&strlen(MINO_AI_CA)>0;}
  void askAI(){
    char question[112];unsigned level;uint32_t generation;
    {std::lock_guard<std::mutex> lock(mutex);if(!aiPending)return;aiPending=false;memcpy(question,aiQuestion,sizeof(question));memset(aiQuestion,0,sizeof(aiQuestion));level=aiLevel;generation=aiGeneration;}
    if(!aiConfigured()||ESP.getFreeHeap()<50000)return;
    WiFiClientSecure tls;tls.setCACert(MINO_AI_CA);tls.setHandshakeTimeout(4);
    HTTPClient http;http.setConnectTimeout(3500);http.setTimeout(6500);http.useHTTP10(true);
    if(!http.begin(tls,MINO_AI_URL))return;
    http.addHeader("Content-Type","application/json");
    if(strlen(MINO_AI_TOKEN)>0)http.addHeader("Authorization",String("Bearer ")+MINO_AI_TOKEN);
    JsonDocument request;request["message"]=question;request["life_stage"]=level;String payload;serializeJson(request,payload);
    int status=http.POST(payload);if(status==200&&(http.getSize()<0||http.getSize()<8192)){
      JsonDocument filter,doc;filter["action"]=true;filter["reply"]=true;
      if(!deserializeJson(doc,http.getStream(),DeserializationOption::Filter(filter))){
        const char* action=doc["action"]|"none";const char* const allowed[]={"happy","sad","surprise","heart","wink","dance","sleep","wake"};
        for(const char* a:allowed)if(!strcmp(a,action)){std::lock_guard<std::mutex> lock(mutex);if(generation==aiGeneration){strncpy(aiAction,a,sizeof(aiAction)-1);aiResult=true;}break;}
      }
    }
    http.end();memset(question,0,sizeof(question));
  }
  void loop(){
    for(;;){
      const uint32_t now=millis();
      if(!ready.load()||WiFi.status()!=WL_CONNECTED){if(mqtt.connected())disconnectMqtt();timeStarted=false;vTaskDelay(pdMS_TO_TICKS(500));continue;}
      if(!timeStarted){configTime(0,0,"pool.ntp.org","time.cloudflare.com");timeStarted=true;}
      if(time(nullptr)<1704067200){vTaskDelay(pdMS_TO_TICKS(1000));continue;} // TLS requires plausible UTC
      if(mqttConfigured()&&initialized){
        if(!mqtt.connected()&&now-lastConnect>=15000u&&ESP.getFreeHeap()>60000){
          lastConnect=now;char availability[64],clientId[24];topic(availability,sizeof(availability),"availability");snprintf(clientId,sizeof(clientId),"mino-%s",id);
          if(mqtt.connect(clientId,MINO_MQTT_USER,MINO_MQTT_PASSWORD,availability,0,true,"offline")){discovery();publishState();lastPublish=now;}
        }
        if(mqtt.connected()){mqtt.loop();if(now-lastPublish>=5000u){publishState();lastPublish=now;}}
      }
      if(strlen(MINO_GITHUB_CA)>0&&(!checked||checkRequested.load()||now-lastCheck>=INTERVAL)&&ESP.getFreeHeap()>65000u){
        checkRequested=false;checked=true;lastCheck=now;checkGithub();
      }
      if(aiConfigured()&&ESP.getFreeHeap()>60000u)askAI();
      vTaskDelay(pdMS_TO_TICKS(150));
    }
  }
  static void entry(void* x){static_cast<OnlineServices*>(x)->loop();}
 public:
  void begin(const char* idValue){
    if(!mqttConfigured()&&strlen(MINO_GITHUB_CA)==0&&!aiConfigured())return;
    strncpy(id,idValue,sizeof(id)-1);
    if(mqttConfigured()){mqttTls.setCACert(MINO_MQTT_CA);mqttTls.setHandshakeTimeout(4);mqtt.setServer(MINO_MQTT_HOST,MINO_MQTT_PORT);mqtt.setSocketTimeout(3);initialized=mqtt.setBufferSize(1024);}
    if(xTaskCreate(entry,"mino-net",10240,this,1,nullptr)!=pdPASS)Serial.println("Mino Wi-Fi servis gorevi baslatilamadi");
  }
  void snapshot(const char* s,bool isReady){std::lock_guard<std::mutex> lock(mutex);strncpy(snapshotText,s,sizeof(snapshotText)-1);snapshotText[sizeof(snapshotText)-1]=0;ready=isReady;}
  void requestCheck(){checkRequested=true;}
  void cancelAI(){std::lock_guard<std::mutex> lock(mutex);++aiGeneration;aiPending=aiResult=false;memset(aiQuestion,0,sizeof(aiQuestion));}
  bool requestAI(const char* question,unsigned level){
    if(!aiConfigured()||!ready.load()||!question||!question[0]||strlen(question)>=sizeof(aiQuestion))return false;
    std::lock_guard<std::mutex> lock(mutex);const uint32_t now=millis();
    if(aiPending||(aiUsed&&now-lastAI<15000u))return false;
    strcpy(aiQuestion,question);aiLevel=level;aiPending=true;aiUsed=true;lastAI=now;return true;
  }
  bool action(char* result,size_t n){std::lock_guard<std::mutex> lock(mutex);if(!aiResult||n<sizeof(aiAction))return false;memcpy(result,aiAction,sizeof(aiAction));aiResult=false;return true;}
  bool notice(char* tag,size_t n){std::lock_guard<std::mutex> lock(mutex);if(!newNotice||n<sizeof(newTag))return false;memcpy(tag,newTag,sizeof(newTag));newNotice=false;return true;}
};
