#pragma once
// ESP32 WebServer taklidi: istek siraya girer, gercekteki gibi loop() icindeki handleClient() isler.
#include "Arduino.h"
#include <deque>
inline constexpr int HTTP_GET=1,HTTP_POST=3;
struct WebCall{int id;std::string path;std::map<std::string,std::string> args;int method;};
struct WebReply{int id,code;uint32_t at;std::string body;};
struct WebMock{bool open=false;std::deque<WebCall> in;std::deque<WebReply> out;};
inline WebMock webMock;
class WebServer{
  std::map<std::string,std::pair<int,std::function<void()>>> routes;WebCall now{};
 public:
  explicit WebServer(int){}
  void on(const char* p,int m,std::function<void()> f){routes[p]={m,f};}
  void begin(){webMock.open=true;}
  void stop(){webMock.open=false;webMock.in.clear();}
  String arg(const char* k){auto i=now.args.find(k);return i==now.args.end()?String():i->second;}
  void send(int code,const char*,const String& body){webMock.out.push_back({now.id,code,board.now,body});}
  void handleClient(){
    if(webMock.in.empty())return;
    now=webMock.in.front();webMock.in.pop_front();auto r=routes.find(now.path);
    if(r==routes.end()||r->second.first!=now.method){send(404,"text/plain","yok");return;}
    r->second.second();
  }
};
