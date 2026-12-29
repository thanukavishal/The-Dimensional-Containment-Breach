#pragma once
#include <cstdlib>
#include <glut.h>

// Interior lighting and low mist only; owns no architecture, wall textures or UV data.
class TempleAtmosphere {
public:
    void init();
    void lighting(float time,bool torchLightsOn,bool relicPresent,bool wireframe) const;
    void drawMist(float eyeX,float eyeY,float eyeZ,float yaw,float time,float waterHeight,bool wireframe) const;
    void toggleMist() { mistEnabled=!mistEnabled; }
private:
    GLuint softTexture=0;
    bool mistEnabled=true;
};
