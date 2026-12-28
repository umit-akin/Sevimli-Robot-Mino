#include "../MINO_C3/neck.h"
#include <cassert>
#include <iostream>
int main(){
 int n=0;
 for(int p=-100;p<=100;++p)for(int y=-100;y<=100;++y){
   auto a=Neck::mix(p,y),b=Neck::mix(-p,-y);
   assert(Neck::absI(a.left)<=Neck::MOTOR_LIMIT&&Neck::absI(a.right)<=Neck::MOTOR_LIMIT);
   assert(a.left==-b.left&&a.right==-b.right);
   if(!p)assert(a.left==-a.right);
   if(!y)assert(a.left==a.right);
   for(int c:{70,90,110}) for(int s:{-1,1}){
     int v=Neck::servoAngle(c,s,a.left);assert(v>=50&&v<=130);
   }
   ++n;
 }
 assert(Neck::mix(7,0).left==7&&Neck::mix(7,0).right==7);
 assert(Neck::mix(0,12).left==12&&Neck::mix(0,12).right==-12);
 assert(Neck::validJog(8,15)&&!Neck::validJog(9,0)&&!Neck::validJog(0,-16));
 std::cout<<"PASS differential mixer: "<<n<<" combinations\n";
}
