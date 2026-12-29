#pragma once
#include <algorithm>

// Gameplay state only; solving the side mechanism releases the trap.
class TempleTrap {
public:
    enum class Phase { Dormant, Sealing, Flooding, Full, Draining, Cleared };
    static constexpr float FILL_SECONDS=120.0f;
    static constexpr float MAX_WATER=7.8f;
    bool canRelease() const { return state==Phase::Sealing || state==Phase::Flooding; }
    bool release() {
        if(!canRelease()) return false;
        state=Phase::Draining;
        return true;
    }
    bool collect() {
        if(collected()) return false;
        state=Phase::Sealing;
        return true;
    }
    void update(float dt) {
        dt=(std::max)(0.0f,(std::min)(dt,0.1f));
        if(state==Phase::Sealing) {
            sealTime=(std::min)(2.0f,sealTime+dt);
            if(sealTime>=2.0f) state=Phase::Flooding;
        } else if(state==Phase::Flooding) {
            water=(std::min)(MAX_WATER,water+dt*MAX_WATER/FILL_SECONDS);
            health=(std::min)(health,1.0f-water/MAX_WATER);
            if(water>=MAX_WATER) state=Phase::Full;
        } else if(state==Phase::Draining) {
            water=(std::max)(0.0f,water-dt*MAX_WATER/12.0f);
            sealTime=(std::max)(0.0f,sealTime-dt);
            if(water==0 && sealTime==0) state=Phase::Cleared;
        }
    }
    void reset() { state=Phase::Dormant; sealTime=0; water=0; health=1; }
    bool collected() const { return state!=Phase::Dormant; }
    bool exitLocked() const { return collected() && !(state==Phase::Cleared || (state==Phase::Draining && sealTime==0)); }
    Phase phase() const { return state; }
    float waterHeight() const { return water; }
    float fillFraction() const { return water/MAX_WATER; }
    float healthFraction() const { return health; }
    bool fatal() const { return state==Phase::Full; }
    float doorY() const { return 12.0f-(12.0f-2.5f)*(sealTime/2.0f); }
    static bool nearAltar(float x,float y,float z) {
        // The dais collider stops the camera at 3.55m: allow pickup from its outer edge.
        return x*x+z*z<4.7f*4.7f && y>=0.8f && y<=4.0f;
    }
private:
    Phase state=Phase::Dormant;
    float sealTime=0;
    float water=0;
    float health=1;
};
