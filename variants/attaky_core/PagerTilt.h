#pragma once
#include <math.h>
#include <stdint.h>

// Use the resting gravity vector so rotation of the panel or IMU doesn't matter.
struct PagerTilt {
  float x=0,y=0,z=0;
  unsigned still=0, moved=0;
  uint32_t started=0;
  bool sample(float a,float b,float c,uint32_t now) {
    float length=sqrtf(a*a+b*b+c*c);
    if (length<512 || length>30000) { moved=0; return false; }
    a/=length; b/=length; c/=length;
    float dot=a*x+b*y+c*z;
    if (!still || (still<5 && dot<0.985f)) {
      x=a; y=b; z=c;
      still=1; moved=0;
      return false;
    }
    if (still<5) { ++still; return false; }
    if (dot>0.978f) { moved=0; started=0; return false; }
    if (!started) started=now;
    if (now-started>4500 || dot< -0.35f) { still=moved=0; return false; }
    if (dot>0.9063f) { moved=0; return false; }
    return ++moved>=3;
  }
};
