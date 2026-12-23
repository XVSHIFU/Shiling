// Private to one instance of the extension renderer. No screen coordinates
// or pointer samples leave the tab. No dynamic WebAssembly execution.
#include "companion_motion.h"
namespace {
shiling_motion::Body body;
shiling_motion::Pose pose;
}
extern "C" {
void sh_grab(float x,float y,float px,float py,double t){body.grab(x,y,px,py,t);}
void sh_pull(float px,float py,double t){body.pull(px,py,t);}
int sh_drop(double t,int animate){body.drop(t,animate!=0);return body.phase==shiling_motion::Flying;}
int sh_step(double t,float left,float top,float right,float bottom,int animate){
    body.advance(t,{left,top,right,bottom},animate!=0);
    pose=body.pose();
    return int(body.phase);
}
const float *sh_pose(){return &pose.x;}
}
