#include "JungleVegetation.h"
#include "JungleTerrain.h"
#include <glut.h>
#include <cmath>
#include <cstdint>

namespace {
constexpr float PI=JungleTerrain::PI;
float randomValue(int seed) {
    uint32_t h=uint32_t(seed)*747796405u+2891336453u;
    h=((h>>((h>>28)+4))^h)*277803737u;
    return float((h^(h>>22))&65535)/65535.0f;
}
bool plantingSpace(float x,float z,float radius) {
    // Reserve the trail and generous aprons around both puzzle props, including their prompts.
    if(std::fabs(x-JungleTerrain::pathCenter(z))<2.05f+radius) return false;
    if(z<-8.0f+radius || !JungleTerrain::insideBoundary(x,z,radius+0.9f)) return false;
    if(std::fabs(x+3.6f)<2.1f+radius && std::fabs(z+3)<2.4f+radius) return false;
    if(std::fabs(x-4)<2.3f+radius && std::fabs(z+7.3f)<2.8f+radius) return false;
    return true;
}
}

void JungleVegetation::triangle(Point a,Point b,Point c,Color color,float variation) {
    Point u={b.x-a.x,b.y-a.y,b.z-a.z},v={c.x-a.x,c.y-a.y,c.z-a.z};
    Point n={u.y*v.z-u.z*v.y,u.z*v.x-u.x*v.z,u.x*v.y-u.y*v.x};
    float length=std::sqrt(n.x*n.x+n.y*n.y+n.z*n.z);
    if(length<0.000001f) return;
    n={n.x/length,n.y/length,n.z/length};
    vertices.push_back({a,n,color});
    vertices.push_back({b,n,{color.r*(1+variation),color.g*(1+variation),color.b*(1+variation)}});
    vertices.push_back({c,n,color});
}

void JungleVegetation::leaf(Point base,Point tip,float width,Color color) {
    float dx=tip.x-base.x,dz=tip.z-base.z;
    float horizontal=std::hypot(dx,dz);
    float sx=horizontal>0.0001f?-dz/horizontal:1;
    float sz=horizontal>0.0001f?dx/horizontal:0;
    Point center={(base.x+tip.x)*0.5f,(base.y+tip.y)*0.5f,(base.z+tip.z)*0.5f};
    Point left={center.x+sx*width,center.y,center.z+sz*width};
    Point right={center.x-sx*width,center.y,center.z-sz*width};
    // A flat diamond needs only two triangles, with no veins or subdivisions.
    triangle(base,left,tip,color);
    triangle(base,tip,right,color);
}

void JungleVegetation::stem(Point a,Point b,float width,Color color) {
    // Two crossed ribbons keep fine stalks visible from different viewing directions.
    triangle({a.x-width,a.y,a.z},{a.x+width,a.y,a.z},b,color);
    triangle({a.x,a.y,a.z-width},{a.x,a.y,a.z+width},b,color);
}

void JungleVegetation::fern(float x,float z,float size,float yaw,int seed,float groundY) {
    Point base={x,groundY+0.015f,z};
    Color green={0.15f,0.34f+randomValue(seed)*0.09f,0.08f};
    // A small radial rosette replaces the many fronds and tiny paired leaflets.
    for(int frond=0;frond<5;++frond) {
        float angle=yaw+frond*2*PI/5;
        float reach=size*(0.78f+randomValue(seed+frond+91)*0.25f);
        Point tip={x+std::cos(angle)*reach,base.y+size*0.48f,z+std::sin(angle)*reach};
        leaf(base,tip,size*0.17f,green);
    }
}

void JungleVegetation::broadleaf(float x,float z,float size,float yaw,int seed,float groundY) {
    Point base={x,groundY+0.015f,z};
    for(int index=0;index<4;++index) {
        float angle=yaw+index*2*PI/4;
        float reach=size*(0.7f+0.3f*randomValue(seed+index));
        float height=size*(0.8f+0.4f*randomValue(seed+index+17));
        Point stalk={x+std::cos(angle)*reach*0.20f,base.y+height*0.35f,z+std::sin(angle)*reach*0.20f};
        Point tip={x+std::cos(angle)*reach,base.y+height,z+std::sin(angle)*reach};
        stem(base,stalk,0.018f*size,{0.17f,0.31f,0.08f});
        leaf(stalk,tip,reach*0.27f,{0.10f+0.025f*(index%3),0.28f+0.035f*index,0.09f});
    }
}

void JungleVegetation::grass(float x,float z,float size,int seed,float groundY) {
    for(int index=0;index<5;++index) {
        float a=randomValue(seed+index*13)*2*PI;
        float height=size*(0.65f+randomValue(seed+index*31)*0.55f);
        float sx=-std::sin(a)*0.035f*size,sz=std::cos(a)*0.035f*size;
        Point tip={x+std::cos(a)*height*0.40f,groundY+height,z+std::sin(a)*height*0.40f};
        triangle({x+sx,groundY+0.01f,z+sz},{x-sx,groundY+0.01f,z-sz},tip,
            {0.24f+0.02f*(index%3),0.35f+0.025f*(index%4),0.10f});
    }
}

void JungleVegetation::vine(Anchor anchor,float length,int seed) {
    auto point=[&](float t) {
        return Point{anchor.x+0.11f*std::sin(t*7+seed),anchor.y-length*t,
            anchor.z+0.13f*std::sin(t*5+seed*0.3f)};
    };
    int segments=int(length*5)+4;
    for(int segment=0;segment<segments;++segment) {
        float t=float(segment)/segments;
        Point root=point(t),next=point(float(segment+1)/segments);
        stem(root,next,0.014f*anchor.size,{0.20f,0.25f,0.085f});
        if(segment%2) continue;
        float angle=segment*2.4f+seed;
        float reach=anchor.size*(0.17f+0.09f*randomValue(seed+segment));
        Point tip={root.x+std::cos(angle)*reach,root.y-reach*0.60f,root.z+std::sin(angle)*reach};
        leaf(root,tip,reach*0.34f,{0.13f,0.32f+randomValue(seed+segment)*0.09f,0.07f});
    }
}

void JungleVegetation::init(const std::vector<Anchor>& trees) {
    vertices.clear(); vertices.reserve(40000);
    // Uneven patches leave pockets of exposed soil instead of carpeting the clearing uniformly.
    for(int candidate=0;candidate<1650;++candidate) {
        float x=-23+46*randomValue(candidate*7+981),z=-8+33*randomValue(candidate*13+317);
        float patch=0.5f+0.5f*std::sin(x*0.67f+std::cos(z*0.48f));
        int kind=candidate%10;
        float size=(kind<2?0.72f:(kind<4?0.72f:0.30f))*(0.7f+randomValue(candidate+591)*0.8f);
        float radius=kind<4?size*1.2f:size*0.8f;
        if(!plantingSpace(x,z,radius) || randomValue(candidate+137)>0.38f+0.45f*patch) continue;
        // Keep the tall plant bodies outside trunks; grass can grow close to exposed roots.
        bool trunk=false;
        for(const auto& tree:trees) if(std::hypot(x-tree.x,z-tree.z)<tree.size*0.65f+radius*0.45f) {trunk=true;break;}
        if(trunk) continue;
        float yaw=randomValue(candidate+291)*2*PI;
        float ground=JungleTerrain::height(x,z);
        if(kind<2) fern(x,z,size,yaw,candidate+800,ground);
        else if(kind<4) broadleaf(x,z,size,yaw,candidate+100,ground);
        else grass(x,z,size,candidate+400,ground);
    }
    // Replace the facade's straight green bars with hanging stems and alternating leaves.
    for(int side=-1;side<=1;side+=2) for(int strand=0;strand<7;++strand) {
        int seed=strand*71+side+401;
        float x=side*(5.4f+strand*0.62f);
        vine({x,7.55f,-8.62f,1.15f},2.6f+randomValue(seed)*2.7f,seed);
    }
}

void JungleVegetation::reeds(float x,float z,float size,float yaw,int seed,float groundY,bool parted) {
    for(int leaf=0;leaf<8;++leaf) {
        float a=yaw+(randomValue(seed+leaf*17)-0.5f)*1.9f;
        float h=size*(0.78f+randomValue(seed+leaf*31)*0.28f);
        Point base={x+0.055f*cosf(a),groundY+0.012f,z+0.055f*sinf(a)};
        Point tip={x+cosf(a)*h*(parted?0.90f:0.28f),groundY+h*(parted?0.39f:1.0f),z+sinf(a)*h*(parted?0.90f:0.28f)};
        float width=0.030f+0.006f*(leaf%3);
        triangle({base.x-sinf(a)*width,base.y,base.z+cosf(a)*width},
            {base.x+sinf(a)*width,base.y,base.z-cosf(a)*width},tip,
            {0.18f+0.02f*(leaf%3),0.34f+0.025f*(leaf%4),0.09f});
    }
}

void JungleVegetation::initFloorPlants(const std::vector<FloorPlant>& plants) {
    vertices.clear();
    for(const auto& plant:plants) {
        if(plant.kind==0) fern(plant.x,plant.z,plant.size,plant.yaw,plant.seed,plant.y);
        else if(plant.kind==1) broadleaf(plant.x,plant.z,plant.size,plant.yaw,plant.seed,plant.y);
        else if(plant.kind==2) grass(plant.x,plant.z,plant.size,plant.seed,plant.y);
        else reeds(plant.x,plant.z,plant.size,plant.yaw,plant.seed,plant.y,plant.kind==4);
    }
}

void JungleVegetation::draw() const {
    glPushAttrib(GL_ENABLE_BIT|GL_LIGHTING_BIT|GL_CURRENT_BIT);
    glDisable(GL_TEXTURE_2D); glDisable(GL_CULL_FACE);
    glLightModeli(GL_LIGHT_MODEL_TWO_SIDE,GL_TRUE);
    glColorMaterial(GL_FRONT_AND_BACK,GL_AMBIENT_AND_DIFFUSE); glEnable(GL_COLOR_MATERIAL);
    GLfloat highlight[]={0.10f,0.14f,0.07f,1},black[]={0,0,0,1};
    glMaterialfv(GL_FRONT_AND_BACK,GL_SPECULAR,highlight);
    glMaterialfv(GL_FRONT_AND_BACK,GL_EMISSION,black); glMaterialf(GL_FRONT_AND_BACK,GL_SHININESS,12);
    glBegin(GL_TRIANGLES);
    for(const auto& vertex:vertices) {
        glColor3f(vertex.color.r,vertex.color.g,vertex.color.b);
        glNormal3f(vertex.normal.x,vertex.normal.y,vertex.normal.z);
        glVertex3f(vertex.position.x,vertex.position.y,vertex.position.z);
    }
    glEnd(); glPopAttrib();
}
