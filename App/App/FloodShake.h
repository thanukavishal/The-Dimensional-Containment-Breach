#pragma once
#include <algorithm>
#include <cmath>

// Angular view offsets only: player position, collisions and HUD never shake.
class FloodShake {
public:
    struct Offset {float yaw,pitch,roll;};
    void update(float dt,bool flooding,float fraction) {
        dt=(std::max)(0.0f,(std::min)(dt,0.1f));time+=dt;
        fraction=(std::max)(0.0f,(std::min)(fraction,1.0f));
        float target=flooding?0.22f+0.78f*fraction:0;
        strength+=(target-strength)*(1-std::exp(-dt*6));
    }
    Offset offset() const {
        return {strength*(0.20f*std::sin(time*18.1f)+0.08f*std::sin(time*29.3f)),
            strength*(0.16f*std::sin(time*21.7f)+0.06f*std::cos(time*31.1f)),
            strength*0.10f*std::sin(time*14.3f)};
    }
    void reset() {strength=0;time=0;}
private:
    float strength=0,time=0;
};
