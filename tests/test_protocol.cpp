#include "../MINO_C3/protocol.h"
#include <cassert>
#include <cstdio>
#include <string>
int main(){
 assert(!Protocol::pinValid(""));assert(!Protocol::pinValid("482731"));assert(!Protocol::pinValid("123456"));
 const char* pin="739418";
 assert(Protocol::pinValid(pin));assert(!Protocol::pinMatches("739419",pin));
 const char* cmd=nullptr;size_t n=0;
 assert(Protocol::extractCommand("739418|feed",11,pin,cmd,n));assert(std::string(cmd,n)=="feed");
 assert(!Protocol::extractCommand("739419|feed",11,pin,cmd,n));
 const char bad[]={'7','3','9','4','1','8','|','f',0,'x'};
 assert(!Protocol::extractCommand(bad,sizeof(bad),pin,cmd,n));
 assert(!Protocol::webAllowed("config MINO|25|35|1|1"));assert(!Protocol::webAllowed("ai dance"));assert(!Protocol::webAllowed("wx 250 1"));assert(Protocol::webAllowed("pet"));assert(!Protocol::webAllowed("join TEST"));
 Protocol::Settings s{};
 assert(Protocol::parseSettings("MINO|100|0|1|0",s));assert(s.bond==100&&s.volume==0&&s.playful==1&&s.online==0);
 assert(!Protocol::parseSettings("MINO|101|0|1|0",s));assert(!Protocol::parseSettings("MINO|0|0|1|2",s));assert(!Protocol::parseSettings("MINO|0|0|1|0extra",s));
 assert(!Protocol::parseSettings("bad\nname|0|0|1|0",s));assert(Protocol::parseSettings("|0|0|1|1",s));assert(std::string(s.name)=="MINO");
 printf("PASS: PIN enforcement, payload extraction, HTTP allowlist, validated atomic settings.\n");
}
