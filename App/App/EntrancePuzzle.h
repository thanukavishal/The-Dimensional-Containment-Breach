#pragma once
#include <array>
#include <cmath>

// Independent of rendering: the same state survives every exterior/interior transition.
class EntrancePuzzle {
public:
    enum Symbol { Sun, Moon, Wave };
    enum class Result { None, Incorrect, Solved };
    static constexpr std::array<int, 3> solution = {Sun, Moon, Wave};
    static const char* name(int symbol) {
        switch(symbol) { case Sun: return "SUN"; case Moon: return "MOON"; default: return "WAVE"; }
    }
    bool solved() const { return unlocked; }
    int selected() const { return selection; }
    int symbol(int index) const { return symbols[index]; }
    float angle(int index) const { return angles[index]; }
    Result result() const { return feedback; }
    void select(int index) { if(index>=0 && index<3) selection=index; }
    void moveSelection(int direction) { selection=(selection+direction+3)%3; }
    void rotate(int direction=1) {
        if(unlocked) return;
        symbols[selection]=(symbols[selection]+direction+3)%3;
        angles[selection]=direction>0 ? -120.0f : 120.0f;
        feedback=Result::None;
    }
    bool submit() {
        if(symbols==solution) { unlocked=true; feedback=Result::Solved; }
        else feedback=Result::Incorrect;
        return unlocked;
    }
    void update(float dt) {
        for(float& angle:angles) {
            float step=600.0f*dt;
            if(std::fabs(angle)<=step) angle=0;
            else angle+=angle>0 ? -step : step;
        }
    }
    static bool nearControls(float x,float y,float z) {
        return distance(x,z,4.0f,-7.3f)<2.6f && y>0.6f && y<3.4f;
    }
    static bool nearClue(float x,float y,float z) {
        return distance(x,z,-3.6f,-3.0f)<2.5f && y>0.6f && y<3.4f;
    }
private:
    static float distance(float x,float z,float tx,float tz) {
        return std::sqrt((x-tx)*(x-tx)+(z-tz)*(z-tz));
    }
    std::array<int,3> symbols = {Wave, Wave, Wave};
    std::array<float,3> angles = {0,0,0};
    int selection=0;
    bool unlocked=false;
    Result feedback=Result::None;
};
