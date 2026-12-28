#pragma once
// Pure, host-testable ideal 1:1 differential mixer.
// p = pitch, y = yaw, normalized motor directions. Physical signs are calibrated separately.
namespace Neck {
constexpr int PITCH_LIMIT=8,YAW_LIMIT=15,MOTOR_LIMIT=20;
constexpr int clamp(int x,int a,int b){return x<a?a:(x>b?b:x);}
constexpr int absI(int x){return x<0?-x:x;}
struct Angles{int left,right;};
constexpr int scale(int v,int m){
  return m>MOTOR_LIMIT ? (v*MOTOR_LIMIT)/m : v;
}
constexpr Angles mix(int pitch,int yaw){
  int p=clamp(pitch,-PITCH_LIMIT,PITCH_LIMIT),y=clamp(yaw,-YAW_LIMIT,YAW_LIMIT);
  int l=p+y,r=p-y,m=absI(l)>absI(r)?absI(l):absI(r);
  return {scale(l,m),scale(r,m)};
}
constexpr int servoAngle(int center,int sign,int offset){
  return clamp(center+sign*offset,0,180);
}
constexpr bool validJog(int p,int y){return p>=-PITCH_LIMIT&&p<=PITCH_LIMIT&&y>=-YAW_LIMIT&&y<=YAW_LIMIT;}
}
