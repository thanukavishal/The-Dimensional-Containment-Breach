#pragma once
#include <algorithm>
#include <cmath>

// Shared by rendered terrain, boundary collision and camera ground following.
namespace JungleTerrain {
constexpr float PI=3.14159265359f;
inline float smooth(float low,float high,float x) {
    float t=(std::max)(0.0f,(std::min)(1.0f,(x-low)/(high-low)));
    return t*t*(3-2*t);
}
inline float pathCenter(float z) {
    // Settle back to the original doorway as the trail approaches the temple.
    return 0.65f*std::sin((z+8)*0.19f)*smooth(-7,-1,z);
}
inline float height(float x,float z) {
    float edge=smooth(2.5f,6.5f,std::fabs(x-pathCenter(z)));
    // Temple and puzzle forecourt remain level; side terrain rises gently.
    float forecourt=smooth(-6.0f,-1.0f,z);
    float waves=0.40f+0.30f*std::sin(x*0.29f+z*0.17f)
        +0.19f*std::cos(z*0.43f-x*0.11f)+0.10f*std::sin(x*0.87f+z*0.63f);
    float cluePad=smooth(1.9f,3.6f,std::hypot(x+3.6f,z+3.0f));
    return waves*edge*forecourt*cluePad;
}
inline float boundaryRadius(float angle) {
    return 22.8f+0.85f*std::sin(angle*3+0.7f)+0.50f*std::sin(angle*7-0.3f);
}
inline bool insideBoundary(float x,float z,float clearance) {
    return std::hypot(x,z-3)<boundaryRadius(std::atan2(z-3,x))-clearance;
}
}
