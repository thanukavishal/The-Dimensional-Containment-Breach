#pragma once
#include <vector>

// Curved, opaque leaf geometry stays crisp from either side without alpha-sorting artifacts.
// Draw is recorded in JungleEnvironment's existing static scenery lists.
class JungleVegetation {
public:
    struct Anchor { float x,y,z,size; };
    struct FloorPlant { int kind; float x,y,z,size,yaw; int seed; };
    void init(const std::vector<Anchor>& trees);
    void initFloorPlants(const std::vector<FloorPlant>& plants);
    void draw() const;
private:
    struct Point { float x,y,z; };
    struct Color { float r,g,b; };
    struct LeafVertex { Point position,normal; Color color; };
    std::vector<LeafVertex> vertices;
    void triangle(Point a,Point b,Point c,Color color,float variation=0);
    void blade(Point base,Point bend,Point tip,float width,Color color,int segments=3);
    void stem(Point a,Point b,float width,Color color);
    void fern(float x,float z,float size,float yaw,int seed,float groundY);
    void broadleaf(float x,float z,float size,float yaw,int seed,float groundY);
    void grass(float x,float z,float size,int seed,float groundY);
    void reeds(float x,float z,float size,float yaw,int seed,float groundY,bool parted);
    void vine(Anchor anchor,float length,int seed);
};
