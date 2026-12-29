#pragma once
#include "TempleRoom.h"
#include "JungleTerrain.h"
#include "JungleVegetation.h"
#include <array>

class JungleEnvironment {
public:
    void init();
    void draw(MeshRenderer& renderer, const TempleTextures& textures, bool wireframe, float doorOpening) const;
    bool isPositionValid(float x, float z, float radius) const;
    static bool nearEntrance(float x, float z) {
        return x > -2.2f && x < 2.2f && z > -9.0f && z < -6.5f;
    }
private:
    struct Tree { float x, z, size, yaw; int variant; };
    struct Boulder { float x,z,sx,sy,sz,yaw; int variant; };
    std::vector<Tree> trees;
    std::vector<Boulder> boulders;
    JungleVegetation undergrowth;
    Mesh box, ground, arch, cliffs, paving;
    std::array<Mesh,4> trunks, crowns, rocks;
    GLuint soilTexture=0,barkTexture=0,rockTexture=0;
    mutable GLuint staticLists[2]={0,0};
    void drawLandscape(MeshRenderer& renderer,const TempleTextures& textures,bool wireframe) const;
};
