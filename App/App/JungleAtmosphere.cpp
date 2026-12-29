#include "JungleAtmosphere.h"
#include "JungleTerrain.h"
#include <algorithm>
#include <cmath>
#include <cstdint>

namespace {
constexpr float PI=JungleTerrain::PI;
constexpr GLfloat air[]={0.31f,0.40f,0.39f,1};
float randomValue(int seed) {
    uint32_t h=uint32_t(seed)*747796405u+2891336453u;
    h=((h>>((h>>28)+4))^h)*277803737u;
    return float((h^(h>>22))&65535)/65535.0f;
}
void light(GLenum id,const GLfloat* position,const GLfloat* diffuse,const GLfloat* ambient,const GLfloat* specular) {
    glEnable(id);
    glLightfv(id,GL_POSITION,position); glLightfv(id,GL_DIFFUSE,diffuse);
    glLightfv(id,GL_AMBIENT,ambient); glLightfv(id,GL_SPECULAR,specular);
    glLightf(id,GL_SPOT_CUTOFF,180); glLightf(id,GL_SPOT_EXPONENT,0);
    glLightf(id,GL_CONSTANT_ATTENUATION,1); glLightf(id,GL_LINEAR_ATTENUATION,0); glLightf(id,GL_QUADRATIC_ATTENUATION,0);
}
struct Point {float x,y,z;};
void quad(Point center,Point right,float width,float height) {
    glTexCoord2f(0,0); glVertex3f(center.x-right.x*width,center.y-height,center.z-right.z*width);
    glTexCoord2f(1,0); glVertex3f(center.x+right.x*width,center.y-height,center.z+right.z*width);
    glTexCoord2f(1,1); glVertex3f(center.x+right.x*width,center.y+height,center.z+right.z*width);
    glTexCoord2f(0,1); glVertex3f(center.x-right.x*width,center.y+height,center.z-right.z*width);
}
}

void JungleAtmosphere::init() {
    time=0; patches.clear();
    if(softTexture) glDeleteTextures(1,&softTexture);
    constexpr int size=128;
    std::vector<unsigned char> pixels(size*size*4);
    for(int y=0;y<size;++y) for(int x=0;x<size;++x) {
        float u=(x+0.5f)*2/size-1,v=(y+0.5f)*2/size-1,r2=u*u+v*v;
        float alpha=r2<1 ? std::exp(-3*r2)*(1-r2)*(1-r2):0;
        int index=(y*size+x)*4;
        pixels[index]=pixels[index+1]=pixels[index+2]=255;
        pixels[index+3]=static_cast<unsigned char>(alpha*255);
    }
    glGenTextures(1,&softTexture); glBindTexture(GL_TEXTURE_2D,softTexture);
    gluBuild2DMipmaps(GL_TEXTURE_2D,GL_RGBA,size,size,GL_RGBA,GL_UNSIGNED_BYTE,pixels.data());
    glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,GL_LINEAR_MIPMAP_LINEAR);
    glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MAG_FILTER,GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_S,GL_CLAMP);
    glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_T,GL_CLAMP);
    for(int i=0;i<64;++i) {
        float x=-23+46*randomValue(i*17+43),z=-7+31*randomValue(i*11+91);
        if(!JungleTerrain::insideBoundary(x,z,1.5f)) continue;
        // Keep the doorway, inscription and lock out of the densest mist banks.
        float density=z<-1 && std::fabs(x)<7?0.18f:1.0f;
        patches.push_back({x,z,3.8f+randomValue(i+581)*3.5f,0.65f+randomValue(i+817)*0.65f,
            randomValue(i+319)*2*PI,density});
    }
}

void JungleAtmosphere::update(float dt) {
    time+=(std::max)(0.0f,(std::min)(dt,0.1f));
}

void JungleAtmosphere::clearColor() const { glClearColor(air[0],air[1],air[2],1); }

void JungleAtmosphere::lighting(bool wireframe) const {
    glEnable(GL_LIGHTING); glEnable(GL_NORMALIZE); glDisable(GL_LIGHT1);
    GLfloat skyAmbient[]={0.17f,0.22f,0.25f,1},zero[]={0,0,0,1};
    glLightModelfv(GL_LIGHT_MODEL_AMBIENT,skyAmbient);
    glLightModeli(GL_LIGHT_MODEL_LOCAL_VIEWER,GL_TRUE);
    GLfloat sunPosition[]={-0.52f,0.82f,0.26f,0};
    GLfloat sunDiffuse[]={1.02f,0.87f,0.64f,1},sunSpecular[]={0.52f,0.43f,0.26f,1};
    light(GL_LIGHT0,sunPosition,sunDiffuse,zero,sunSpecular);
    GLfloat skyPosition[]={0.55f,0.40f,-0.65f,0};
    GLfloat skyDiffuse[]={0.15f,0.23f,0.28f,1},skySpecular[]={0.03f,0.05f,0.06f,1};
    light(GL_LIGHT2,skyPosition,skyDiffuse,zero,skySpecular);
    // Gentle reflected warm fill keeps the facade and its carvings legible under the canopy.
    GLfloat facadePosition[]={-1,5.0f,-3.5f,1};
    GLfloat facadeDiffuse[]={0.30f,0.23f,0.12f,1};
    light(GL_LIGHT3,facadePosition,facadeDiffuse,zero,zero);
    glLightf(GL_LIGHT3,GL_LINEAR_ATTENUATION,0.06f); glLightf(GL_LIGHT3,GL_QUADRATIC_ATTENUATION,0.012f);
    if(mistEnabled && !wireframe) {
        glEnable(GL_FOG); glFogi(GL_FOG_MODE,GL_EXP2); glFogfv(GL_FOG_COLOR,air);
        glFogf(GL_FOG_DENSITY,0.021f); glHint(GL_FOG_HINT,GL_NICEST);
    } else glDisable(GL_FOG);
}

void JungleAtmosphere::draw(float eyeX,float eyeY,float eyeZ,float yaw,bool wireframe) const {
    if(wireframe) return;
    glPushAttrib(GL_ALL_ATTRIB_BITS);
    glDisable(GL_LIGHTING); glDisable(GL_CULL_FACE); glDisable(GL_FOG);
    glEnable(GL_DEPTH_TEST); glDepthMask(GL_FALSE); glEnable(GL_BLEND);
    glEnable(GL_TEXTURE_2D); glBindTexture(GL_TEXTURE_2D,softTexture);
    glTexEnvi(GL_TEXTURE_ENV,GL_TEXTURE_ENV_MODE,GL_MODULATE);
    glPolygonMode(GL_FRONT_AND_BACK,GL_FILL);
    float angle=yaw*PI/180;
    Point right={std::cos(angle),0,std::sin(angle)};
    float forwardX=std::sin(angle),forwardZ=-std::cos(angle);
    if(mistEnabled) {
        struct Puff {Point center;float width,height,opacity,depth;};
        std::vector<Puff> puffs; puffs.reserve(patches.size());
        for(const auto& patch:patches) {
            float x=patch.x+0.85f*std::sin(time*0.055f+patch.phase);
            float z=patch.z+0.50f*std::cos(time*0.043f+patch.phase);
            float ground=JungleTerrain::height(x,z);
            float distance=std::hypot(x-eyeX,z-eyeZ);
            float nearFade=JungleTerrain::smooth(2.0f,6.0f,distance);
            float heightFade=1-JungleTerrain::smooth(3.0f,8.0f,eyeY-ground);
            float depth=(x-eyeX)*forwardX+(z-eyeZ)*forwardZ;
            float pulse=0.90f+0.10f*std::sin(time*0.12f+patch.phase);
            puffs.push_back({{x,ground+0.48f+patch.height*0.25f,z},patch.width,patch.height,
                0.18f*patch.density*nearFade*heightFade*pulse,depth});
        }
        // Alpha mist must composite from back to front; all particles keep depth testing enabled.
        std::sort(puffs.begin(),puffs.end(),[](const Puff& a,const Puff& b){return a.depth>b.depth;});
        glBlendFunc(GL_SRC_ALPHA,GL_ONE_MINUS_SRC_ALPHA); glBegin(GL_QUADS);
        for(const auto& puff:puffs) {
            if(puff.depth < -puff.width || puff.opacity<0.001f) continue;
            glColor4f(0.61f,0.72f,0.68f,puff.opacity); quad(puff.center,right,puff.width,puff.height);
        }
        glEnd();
    }
    // Soft, additive shafts suggest gaps in the canopy; they are not shadow-map lighting.
    glBlendFunc(GL_SRC_ALPHA,GL_ONE);
    const Point landings[]={{-7,0,7},{7,0,11},{-4,0,-0.5f},{10,0,-1}};
    for(int i=0;i<4;++i) {
        Point bottom=landings[i]; bottom.y=JungleTerrain::height(bottom.x,bottom.z)+0.12f;
        Point top={bottom.x-5.4f,bottom.y+8.5f,bottom.z+2.7f};
        Point axis={top.x-bottom.x,top.y-bottom.y,top.z-bottom.z};
        Point view={eyeX-(top.x+bottom.x)*0.5f,eyeY-(top.y+bottom.y)*0.5f,eyeZ-(top.z+bottom.z)*0.5f};
        Point side={axis.y*view.z-axis.z*view.y,axis.z*view.x-axis.x*view.z,axis.x*view.y-axis.y*view.x};
        float length=std::sqrt(side.x*side.x+side.y*side.y+side.z*side.z);
        if(length<0.001f) continue;
        side={side.x/length,side.y/length,side.z/length};
        float fade=JungleTerrain::smooth(1.5f,5.0f,std::hypot(bottom.x-eyeX,bottom.z-eyeZ));
        glColor4f(1,0.84f,0.54f,0.047f*fade*(0.94f+0.06f*std::sin(time*0.18f+i)));
        glBegin(GL_QUADS);
        glTexCoord2f(0,0); glVertex3f(bottom.x-side.x*1.15f,bottom.y-side.y*1.15f,bottom.z-side.z*1.15f);
        glTexCoord2f(1,0); glVertex3f(bottom.x+side.x*1.15f,bottom.y+side.y*1.15f,bottom.z+side.z*1.15f);
        glTexCoord2f(1,1); glVertex3f(top.x+side.x*0.45f,top.y+side.y*0.45f,top.z+side.z*0.45f);
        glTexCoord2f(0,1); glVertex3f(top.x-side.x*0.45f,top.y-side.y*0.45f,top.z-side.z*0.45f);
        glEnd();
    }
    glPopAttrib();
}
