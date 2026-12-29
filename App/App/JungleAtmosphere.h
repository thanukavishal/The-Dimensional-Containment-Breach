#pragma once
#include <vector>
#include <glut.h>

// Exterior-only fixed-function lighting and soft, depth-tested atmosphere.
// The caller brackets the scene with glPushAttrib/glPopAttrib to isolate the interior.
class JungleAtmosphere {
public:
    void init();
    void update(float dt);
    void clearColor() const;
    void lighting(bool wireframe) const;
    void draw(float eyeX,float eyeY,float eyeZ,float yaw,bool wireframe) const;
    void toggleMist() { mistEnabled=!mistEnabled; }
private:
    struct MistPatch { float x,z,width,height,phase,density; };
    std::vector<MistPatch> patches;
    GLuint softTexture=0;
    float time=0;
    bool mistEnabled=true;
};
