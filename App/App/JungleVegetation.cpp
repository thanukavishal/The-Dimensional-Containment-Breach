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

void JungleVegetation::blade(Point base,Point bend,Point tip,float width,Color color,int segments) {
    auto center=[&](float t) {
        float u=1-t;
        return Point{u*u*base.x+2*u*t*bend.x+t*t*tip.x,
            u*u*base.y+2*u*t*bend.y+t*t*tip.y,u*u*base.z+2*u*t*bend.z+t*t*tip.z};
    };
    Point previous[3];
    for(int step=0;step<=segments;++step) {
        float t=float(step)/segments;
        Point p=center(t);
        Point tangent={2*((1-t)*(bend.x-base.x)+t*(tip.x-bend.x)),
            2*((1-t)*(bend.y-base.y)+t*(tip.y-bend.y)),
            2*((1-t)*(bend.z-base.z)+t*(tip.z-bend.z))};
        float horizontal=std::hypot(tangent.x,tangent.z);
        float sx=horizontal>0.0001f?-tangent.z/horizontal:1,sz=horizontal>0.0001f?tangent.x/horizontal:0;
        float w=width*std::pow((std::max)(0.0f,std::sin(PI*t)),0.72f);
        Point current[3]={{p.x+sx*w,p.y,p.z+sz*w},{p.x,p.y+w*0.13f,p.z},{p.x-sx*w,p.y,p.z-sz*w}};
        if(step>0) for(int side=0;side<2;++side) {
            triangle(previous[side],current[side],current[side+1],color,side==0?0.12f:-0.07f);
            triangle(previous[side],current[side+1],previous[side+1],color,side==0?0.08f:-0.04f);
        }
        for(int side=0;side<3;++side) previous[side]=current[side];
    }
}

void JungleVegetation::stem(Point a,Point b,float width,Color color) {
    // Two crossed ribbons keep fine stalks visible from different viewing directions.
    triangle({a.x-width,a.y,a.z},{a.x+width,a.y,a.z},b,color);
    triangle({a.x,a.y,a.z-width},{a.x,a.y,a.z+width},b,color);
}

void JungleVegetation::fern(float x,float z,float size,float yaw,int seed,float groundY) {
    float y=groundY-0.025f;
    Color green={0.15f,0.34f+randomValue(seed)*0.09f,0.08f};
    for(int frond=0;frond<8;++frond) {
        float angle=yaw+frond*2*PI/8+randomValue(seed+frond)*0.25f;
        float length=size*(0.78f+randomValue(seed+frond+91)*0.35f);
        auto point=[&](float t) {
            float reach=length*t;
            return Point{x+std::cos(angle)*reach,y+size*(0.08f+1.65f*t-1.30f*t*t),z+std::sin(angle)*reach};
        };
        for(int segment=0;segment<5;++segment) stem(point(segment/5.0f),point((segment+1)/5.0f),0.008f*size,{0.24f,0.40f,0.10f});
        for(int pair=1;pair<=7;++pair) {
            float t=pair/8.0f;
            Point root=point(t);
            float reach=length*0.29f*std::sin(PI*t)*(1.0f-t*0.35f);
            for(int side=-1;side<=1;side+=2) {
                float a=angle+side*1.10f;
                Point tip={root.x+std::cos(a)*reach,root.y-0.025f*size,root.z+std::sin(a)*reach};
                Point bend={(root.x+tip.x)*0.5f,root.y+0.07f*size,(root.z+tip.z)*0.5f};
                blade(root,bend,tip,reach*0.16f,green,2);
            }
        }
        blade(point(0.82f),point(0.96f),point(1.08f),size*0.035f,green,2);
    }
}

void JungleVegetation::broadleaf(float x,float z,float size,float yaw,int seed,float groundY) {
    float y=groundY-0.025f;
    for(int leaf=0;leaf<6;++leaf) {
        float angle=yaw+leaf*2.4f;
        float reach=size*(0.7f+0.3f*randomValue(seed+leaf));
        float height=size*(0.8f+0.6f*randomValue(seed+leaf+17));
        Point base={x,y+0.05f,z};
        Point stalk={x+std::cos(angle)*reach*0.25f,y+height*0.70f,z+std::sin(angle)*reach*0.25f};
        Point bend={x+std::cos(angle)*reach*0.60f,y+height*1.20f,z+std::sin(angle)*reach*0.60f};
        Point tip={x+std::cos(angle)*reach,y+height*0.60f,z+std::sin(angle)*reach};
        stem(base,stalk,0.018f*size,{0.17f,0.31f,0.08f});
        Color green={0.10f+0.025f*(leaf%3),0.28f+0.035f*(leaf%4),0.09f};
        blade(stalk,bend,tip,reach*0.27f,green,5);
        // A narrow raised midrib follows the same arch as the lamina.
        stalk.y+=0.012f; bend.y+=0.025f; tip.y+=0.012f;
        blade(stalk,bend,tip,0.007f*size,{0.29f,0.43f,0.14f},5);
    }
}

void JungleVegetation::grass(float x,float z,float size,int seed,float groundY) {
    float y=groundY-0.02f;
    for(int leaf=0;leaf<7;++leaf) {
        float a=randomValue(seed+leaf*13)*2*PI;
        float height=size*(0.65f+randomValue(seed+leaf*31)*0.55f);
        Point base={x+std::cos(a)*0.07f,y,z+std::sin(a)*0.07f};
        Point bend={x+std::cos(a)*height*0.16f,y+height*0.8f,z+std::sin(a)*height*0.16f};
        Point tip={x+std::cos(a)*height*0.55f,y+height,z+std::sin(a)*height*0.55f};
        blade(base,bend,tip,0.025f*size,{0.24f+0.02f*(leaf%3),0.35f+0.025f*(leaf%4),0.10f},2);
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
        Point bend={(root.x+tip.x)*0.5f,root.y+0.035f,(root.z+tip.z)*0.5f};
        blade(root,bend,tip,reach*0.34f,{0.13f,0.32f+randomValue(seed+segment)*0.09f,0.07f},3);
    }
}

void JungleVegetation::init(const std::vector<Anchor>& trees) {
    vertices.clear(); vertices.reserve(250000);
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
    // Variable-length strands hang at canopy edges rather than forming a uniform curtain.
    for(size_t tree=0;tree<trees.size();++tree) for(int strand=0;strand<3;++strand) {
        const Anchor& base=trees[tree]; int seed=int(tree)*31+strand*47+119;
        float angle=randomValue(seed)*2*PI,reach=base.size*(1.3f+randomValue(seed+12)*0.5f);
        Anchor start={base.x+std::cos(angle)*reach,base.y,base.z+std::sin(angle)*reach,base.size};
        if(!plantingSpace(start.x,start.z,0.4f)) continue;
        vine(start,base.size*(1.8f+randomValue(seed+17)*2.0f),seed);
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
        float lean=parted?0.75f:0.19f;
        Point base={x+0.055f*cosf(a),groundY+0.012f,z+0.055f*sinf(a)};
        Point bend={x+cosf(a)*h*lean,groundY+h*(parted?0.59f:0.88f),z+sinf(a)*h*lean};
        Point tip={x+cosf(a)*h*(parted?0.90f:0.28f),groundY+h*(parted?0.39f:1.0f),z+sinf(a)*h*(parted?0.90f:0.28f)};
        blade(base,bend,tip,0.030f+0.006f*(leaf%3),{0.18f+0.02f*(leaf%3),0.34f+0.025f*(leaf%4),0.09f},5);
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
