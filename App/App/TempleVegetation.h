#pragma once
#include <cstdlib>
#include <glut.h>
#include "JungleVegetation.h"
#include "MeshRenderer.h"

class TempleVegetation {
public:
    void init();
    void draw(bool wireframe) const;
private:
    JungleVegetation plants;
    Mesh roots;
    mutable GLuint lists[2]={0,0};
    struct Point {float x,y,z;};
    void rootSegment(Point a,Point b,float startRadius,float endRadius);
    void drawGeometry() const;
};
