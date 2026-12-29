#include "TempleVegetation.h"
#include "TempleRoom.h"
#include <algorithm>
#include <cmath>
#include <cstdint>

namespace {
constexpr float PI=3.14159265359f;
float randomValue(int seed) {
    uint32_t h=uint32_t(seed)*747796405u+2891336453u;
    h=((h>>((h>>28)+4))^h)*277803737u;
    return float((h^(h>>22))&65535)/65535.0f;
}
bool clearApproach(float x,float z,float radius) {
    if(std::fabs(x)+radius>12.4f || std::fabs(z)+radius>12.4f) return false;
    if(std::fabs(x)<4.7f+radius && std::fabs(z)<4.7f+radius) return false;
    if((std::fabs(x)<2.9f+radius && std::fabs(z)>9) || (std::fabs(z)<2.9f+radius && std::fabs(x)>9)) return false;
    // Keep access to the spillway, explorer remains, fallen column and the entry corridor open.
    if(std::hypot(x-9.4f,z-9.4f)<3.3f+radius) return false;
    if(std::hypot(x+5.8f,z-6.3f)<1.0f+radius) return false;
    if(x>-7.4f-radius && x<-2.0f+radius && z>-6.8f-radius && z<-2.0f+radius) return false;
    if(std::fabs(x)<2.3f+radius && z>4.7f) return false;
    return true;
}
}

void TempleVegetation::rootSegment(Point a,Point b,float startRadius,float endRadius) {
    Point axis={b.x-a.x,b.y-a.y,b.z-a.z};
    float length=std::sqrt(axis.x*axis.x+axis.y*axis.y+axis.z*axis.z);
    if(length<0.0001f) return;
    axis={axis.x/length,axis.y/length,axis.z/length};
    Point side={axis.z,0,-axis.x};
    float horizontal=std::hypot(side.x,side.z);
    if(horizontal<0.0001f) side={1,0,0};
    else side={side.x/horizontal,0,side.z/horizontal};
    Point up={axis.y*side.z-axis.z*side.y,axis.z*side.x-axis.x*side.z,axis.x*side.y-axis.y*side.x};
    constexpr int sides=7;
    int first=int(roots.vertices.size());
    for(int end=0;end<2;++end) for(int slice=0;slice<=sides;++slice) {
        float angle=slice*2*PI/sides,radius=end?endRadius:startRadius;
        Point center=end?b:a;
        roots.addVertex(center.x+radius*(side.x*std::cos(angle)+up.x*std::sin(angle)),
            center.y+radius*(side.y*std::cos(angle)+up.y*std::sin(angle)),
            center.z+radius*(side.z*std::cos(angle)+up.z*std::sin(angle)));
    }
    for(int slice=0;slice<sides;++slice)
        roots.addFace({first+slice,first+slice+1,first+slice+sides+2,first+slice+sides+1});
}

void TempleVegetation::init() {
    roots=Mesh();
    for(GLuint& list:lists) {if(list) glDeleteLists(list,1);list=0;}
    std::vector<JungleVegetation::FloorPlant> layout;
    const float column=TempleRoom::COL_DIST;
    int columnIndex=0;
    for(int sideX=-1;sideX<=1;sideX+=2) for(int sideZ=-1;sideZ<=1;sideZ+=2,++columnIndex) {
        float cx=sideX*column,cz=sideZ*column;
        for(int root=0;root<7;++root) {
            int seed=columnIndex*117+root*31+713;
            float angle=root*2*PI/7+0.35f*columnIndex;
            float dx=std::cos(angle),dz=std::sin(angle);
            // Leave the skeleton beside the southwest column exposed.
            if(sideX<0 && sideZ>0 && dx>0.2f && dz<0.4f) continue;
            float edge=0.72f/(std::max)(std::fabs(dx),std::fabs(dz));
            float reach=0.75f+randomValue(seed)*0.28f;
            const float radii[]={0.51f,edge*0.85f,edge+0.04f,edge+0.22f,edge+reach*0.70f,edge+reach};
            const float heights[]={0.60f,0.47f,0.43f,0.14f,0.055f,0.018f};
            Point previous={};
            for(int step=0;step<6;++step) {
                float curve=step>2?0.10f*std::sin(step*1.1f+seed):0;
                Point current={cx+dx*radii[step]-dz*curve,heights[step],cz+dz*radii[step]+dx*curve};
                if(step>0) rootSegment(previous,current,0.13f*(1-(step-1)/5.5f),0.13f*(1-step/5.5f));
                if(step==4) {
                    Point branch={current.x+dx*0.3f-dz*0.25f,0.025f,current.z+dz*0.3f+dx*0.25f};
                    rootSegment(current,branch,0.035f,0.009f);
                }
                previous=current;
            }
        }
        // Small clusters occupy the outer side of each base, not the altar-facing route.
        for(int plant=0;plant<16;++plant) {
            int seed=columnIndex*317+plant*71+983;
            float angle=randomValue(seed)*2*PI,radius=1.10f+randomValue(seed+17)*1.0f;
            float x=cx+std::cos(angle)*radius,z=cz+std::sin(angle)*radius;
            int kind=plant<4?0:(plant<6?1:2);
            float size=kind==2?0.18f+randomValue(seed+9)*0.13f:0.34f+randomValue(seed+9)*0.24f;
            if(clearApproach(x,z,size*1.2f)) layout.push_back({kind,x,0,z,size,angle,seed});
        }
    }
    // Damp floor pockets near corners; no plants are attached to the wall surfaces.
    for(int i=0;i<58;++i) {
        int seed=i*117+917;
        float x=(i%2?1.0f:-1.0f)*(10.4f+randomValue(seed)*1.0f);
        float z=(i%4<2?1.0f:-1.0f)*(8.9f+randomValue(seed+41)*2.6f);
        int kind=i%5==0?1:(i%3==0?0:2);
        float size=kind==2?0.19f:0.37f+randomValue(seed+19)*0.16f;
        if(clearApproach(x,z,size*1.2f)) layout.push_back({kind,x,0,z,size,randomValue(seed+73)*2*PI,seed});
    }
    roots.computeNormals();
    plants.initFloorPlants(layout);
}

void TempleVegetation::drawGeometry() const {
    glDisable(GL_TEXTURE_2D);glDisable(GL_CULL_FACE);glDisable(GL_COLOR_MATERIAL);
    GLfloat bark[]={0.28f,0.21f,0.12f,1},specular[]={0.05f,0.05f,0.03f,1},black[]={0,0,0,1};
    glMaterialfv(GL_FRONT_AND_BACK,GL_AMBIENT_AND_DIFFUSE,bark);
    glMaterialfv(GL_FRONT_AND_BACK,GL_SPECULAR,specular);
    glMaterialfv(GL_FRONT_AND_BACK,GL_EMISSION,black);glMaterialf(GL_FRONT_AND_BACK,GL_SHININESS,5);
    MeshRenderer renderer;renderer.renderSolid(roots);
    plants.draw();
}

void TempleVegetation::draw(bool wireframe) const {
    glPushAttrib(GL_ALL_ATTRIB_BITS);glEnable(GL_NORMALIZE);
    glPolygonMode(GL_FRONT_AND_BACK,wireframe?GL_LINE:GL_FILL);
    GLuint& list=lists[wireframe?1:0];
    if(!list) {
        list=glGenLists(1);
        if(list) {glNewList(list,GL_COMPILE);drawGeometry();glEndList();}
    }
    if(list) glCallList(list);else drawGeometry();
    glPopAttrib();
}
