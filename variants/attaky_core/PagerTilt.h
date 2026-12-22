#pragma once
#include <math.h>
#include <stdint.h>

// QMI8658 at +/-4g. On this Pager, screen up is positive Z.
// Arm only after a quiet face-up rest, then require a sustained viewing angle.
struct PagerTilt {
  float x=0,y=0,z=0;
  unsigned still=0, moved=0;
  uint32_t started=0,last=0;
  bool lifting=false;
  void reset() { still=moved=0; lifting=false; }
  bool sample(float a,float b,float c,uint32_t now) {
    if (now-last>300) reset();
    last=now;
    float length=sqrtf(a*a+b*b+c*c);
    if (length<5000 || length>12500) { reset(); return false; }
    a/=length; b/=length; c/=length;
    float dot=a*x+b*y+c*z;
    bool steady=length>=7400 && length<=9000;
    if (still<17) {
      if (!steady || c<0.966f) { reset(); return false; }
      if (!still || dot<0.9975f) { x=a; y=b; z=c; still=1; }
      else ++still;
      return false;
    }
    if (!lifting) {
      if (c>0.927f) return false;
      lifting=true; started=now;
    }
    // Allow an overshoot past vertical during pickup. Reject a flip beyond 130 degrees.
    if (now-started>2400 || c< -0.643f) { reset(); return false; }
    if (c>0.966f) { reset(); return false; }
    // Reject brief bumps, spinning on a desk and continued movement.
    if (!steady || c>0.7071f || dot>0.7661f) { moved=0; return false; }
    if (!moved || a*vx+b*vy+c*vz<0.9848f) {
      vx=a; vy=b; vz=c; moved=1;
    } else ++moved;
    if (moved<5 || now-started<300) return false;
    reset();
    return true;
  }
  float vx=0,vy=0,vz=0;
};
