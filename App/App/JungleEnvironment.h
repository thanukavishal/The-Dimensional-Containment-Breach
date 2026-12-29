#pragma once
#include "TempleRoom.h"

class JungleEnvironment {
public:
    void init();
    void draw(MeshRenderer& renderer, const TempleTextures& textures, bool wireframe, float doorOpening) const;
    bool isPositionValid(float x, float z, float radius) const;
    static bool nearEntrance(float x, float z) {
        return x > -2.2f && x < 2.2f && z > -9.0f && z < -6.5f;
    }
private:
    struct Tree { float x, z, size; };
    std::vector<Tree> trees;
    Mesh box, ground, arch;
};
