#include "../MINO_C3/pet.h"
#include <cassert>
#include <cstring>
int main(){
 Pet p;p.begin(0);assert(p.feed(0));assert(p.s.food==82);assert(!p.feed(100));
 assert(p.pet(1200));assert(p.s.pets==1);assert(p.game(2400,2));assert(!p.game(3500,1));assert(p.guess(2500,2)==-1);
 assert(p.guess(3600,2)==1);assert(p.s.wins==1);assert(p.s.energy==77);
 assert(p.update(301000,true));assert(p.s.energy==83);assert(p.s.food==80);
 char b[24];p.status(b,sizeof(b),25,false);assert(strlen(b)==20);assert(!strcmp(b,"F080B025E083S0G1W001"));
 printf("PASS: feed, pet, cooldown, game, powered decay, BLE status 20 bytes.\n");
}
