#include "TempleAtmosphere.h"
#include <algorithm>
#include <cmath>
#include <vector>

namespace {
constexpr float PI=3.14159265359f;
float smooth(float low,float high,float value) {
    float t=(std::max)(0.0f,(std::min)(1.0f,(value-low)/(high-low)));
    return t*t*(3-2*t);
}
void pointLight(GLenum id,float x,float y,float z,float r,float g,float b,float linear,float quadratic) {
    GLfloat position[]={x,y,z,1},diffuse[]={r,g,b,1},ambient[]={0,0,0,1};
    GLfloat specular[]={r*0.40f,g*0.40f,b*0.40f,1};
    glEnable(id); glLightfv(id,GL_POSITION,position);glLightfv(id,GL_DIFFUSE,diffuse);
    glLightfv(id,GL_AMBIENT,ambient);glLightfv(id,GL_SPECULAR,specular);
    glLightf(id,GL_CONSTANT_ATTENUATION,1);glLightf(id,GL_LINEAR_ATTENUATION,linear);
    glLightf(id,GL_QUADRATIC_ATTENUATION,quadratic);
    glLightf(id,GL_SPOT_CUTOFF,180);glLightf(id,GL_SPOT_EXPONENT,0);
}
}

void TempleAtmosphere::init() {
    if(softTexture) glDeleteTextures(1,&softTexture);
    constexpr int size=64;
    std::vector<unsigned char> pixels(size*size*4);
    for(int y=0;y<size;++y) for(int x=0;x<size;++x) {
        float u=(x+0.5f)*2/size-1,v=(y+0.5f)*2/size-1,r2=u*u+v*v;
        float alpha=r2<1?std::exp(-3.0f*r2)*(1-r2)*(1-r2):0;
        int index=(y*size+x)*4;
        pixels[index]=pixels[index+1]=pixels[index+2]=255;
        pixels[index+3]=static_cast<unsigned char>(alpha*255);
    }
    glGenTextures(1,&softTexture);glBindTexture(GL_TEXTURE_2D,softTexture);
    gluBuild2DMipmaps(GL_TEXTURE_2D,GL_RGBA,size,size,GL_RGBA,GL_UNSIGNED_BYTE,pixels.data());
    glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,GL_LINEAR_MIPMAP_LINEAR);
    glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MAG_FILTER,GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_S,GL_CLAMP);
    glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_T,GL_CLAMP);
}

void TempleAtmosphere::lighting(float time,bool torchLightsOn,bool relicPresent,bool wireframe) const {
    glEnable(GL_LIGHTING);glEnable(GL_NORMALIZE);glDisable(GL_FOG);
    glLightModeli(GL_LIGHT_MODEL_LOCAL_VIEWER,GL_TRUE);
    GLfloat ambient[]={wireframe?0.36f:0.18f,wireframe?0.36f:0.20f,wireframe?0.36f:0.22f,1};
    glLightModelfv(GL_LIGHT_MODEL_AMBIENT,ambient);
    // Dim overhead bounce leaves the four wall pools and relic as the visual focus.
    float bounce=0.93f+0.04f*std::sin(time*4.7f)+0.03f*std::cos(time*8.1f);
    pointLight(GL_LIGHT0,0,6.5f,0,0.23f*bounce,0.18f*bounce,0.105f*bounce,0.035f,0.015f);
    if(!torchLightsOn) glDisable(GL_LIGHT0);
    // Each local source represents a pair of sconces flanking one doorway.
    const float positions[][2]={{0,-11.9f},{0,11.9f},{-11.9f,0},{11.9f,0}};
    for(int wall=0;wall<4;++wall) {
        float phase=wall*1.73f;
        float flicker=0.92f+0.055f*std::sin(time*6.2f+phase)+0.025f*std::cos(time*11.3f+phase);
        GLenum id=GL_LIGHT2+wall;
        pointLight(id,positions[wall][0],3.95f,positions[wall][1],
            0.98f*flicker,0.57f*flicker,0.24f*flicker,0.10f,0.022f);
        if(!torchLightsOn) glDisable(id);
    }
    // A quiet cool fill keeps rubble, columns and the escape route readable.
    GLfloat fillPosition[]={0.20f,0.85f,0.40f,0},fillDiffuse[]={0.075f,0.115f,0.15f,1};
    GLfloat zero[]={0,0,0,1};
    glEnable(GL_LIGHT6);glLightfv(GL_LIGHT6,GL_POSITION,fillPosition);
    glLightfv(GL_LIGHT6,GL_DIFFUSE,fillDiffuse);glLightfv(GL_LIGHT6,GL_AMBIENT,zero);glLightfv(GL_LIGHT6,GL_SPECULAR,zero);
    glLightf(GL_LIGHT6,GL_SPOT_CUTOFF,180);
    glDisable(GL_LIGHT7);
    if(relicPresent) {
        // Relic::updateLight supplies its position, colour and pulse before this call.
        glEnable(GL_LIGHT1);
        GLfloat localAmbient[]={0.025f,0.040f,0.055f,1};
        glLightfv(GL_LIGHT1,GL_AMBIENT,localAmbient);
        glLightf(GL_LIGHT1,GL_CONSTANT_ATTENUATION,1);
        glLightf(GL_LIGHT1,GL_LINEAR_ATTENUATION,0.16f);
        glLightf(GL_LIGHT1,GL_QUADRATIC_ATTENUATION,0.055f);
    } else glDisable(GL_LIGHT1);
}

void TempleAtmosphere::drawMist(float eyeX,float eyeY,float eyeZ,float yaw,float time,float waterHeight,bool wireframe) const {
    if(!mistEnabled || wireframe) return;
    // Ground mist disappears as flooding covers the floor, and returns during drainage.
    float dry=1-smooth(0.03f,0.70f,waterHeight);
    if(dry<0.001f) return;
    struct Patch {float x,z,width,phase;};
    const Patch patches[]={{-9,-8,3.2f,0},{9,-8,3.0f,1.1f},{-10,0,3.5f,2.4f},
        {10,-1,2.8f,3.1f},{-8,9,3.2f,4.0f},{5,10.7f,2.4f,5.2f},
        {-1,-10,2.6f,1.7f},{-5,-5.7f,2.4f,3.7f},{5,5,2.5f,0.7f},{-10,5.8f,2.8f,4.7f}};
    struct Puff {float x,y,z,width,opacity,depth;};
    Puff puffs[10];
    float angle=yaw*PI/180,rx=std::cos(angle),rz=std::sin(angle),fx=std::sin(angle),fz=-std::cos(angle);
    for(int i=0;i<10;++i) {
        const Patch& patch=patches[i];
        float x=patch.x+0.33f*std::sin(time*0.075f+patch.phase);
        float z=patch.z+0.24f*std::cos(time*0.058f+patch.phase);
        float distance=std::hypot(x-eyeX,z-eyeZ);
        float fade=smooth(1.8f,4.3f,distance)*(1-smooth(3.5f,7.5f,eyeY));
        puffs[i]={x,0.31f+0.04f*std::sin(time*0.10f+patch.phase),z,patch.width,
            0.13f*dry*fade,(x-eyeX)*fx+(z-eyeZ)*fz};
    }
    std::sort(puffs,puffs+10,[](const Puff& a,const Puff& b){return a.depth>b.depth;});
    glPushAttrib(GL_ALL_ATTRIB_BITS);
    glDisable(GL_LIGHTING);glDisable(GL_FOG);glDisable(GL_CULL_FACE);
    glEnable(GL_DEPTH_TEST);glDepthMask(GL_FALSE);
    glEnable(GL_BLEND);glBlendFunc(GL_SRC_ALPHA,GL_ONE_MINUS_SRC_ALPHA);
    glEnable(GL_TEXTURE_2D);glBindTexture(GL_TEXTURE_2D,softTexture);
    glTexEnvi(GL_TEXTURE_ENV,GL_TEXTURE_ENV_MODE,GL_MODULATE);
    glPolygonMode(GL_FRONT_AND_BACK,GL_FILL);
    glBegin(GL_QUADS);
    for(const auto& puff:puffs) {
        if(puff.depth < -puff.width || puff.opacity<0.001f) continue;
        glColor4f(0.43f,0.52f,0.51f,puff.opacity);
        float w=puff.width,h=0.44f;
        glTexCoord2f(0,0);glVertex3f(puff.x-rx*w,puff.y-h,puff.z-rz*w);
        glTexCoord2f(1,0);glVertex3f(puff.x+rx*w,puff.y-h,puff.z+rz*w);
        glTexCoord2f(1,1);glVertex3f(puff.x+rx*w,puff.y+h,puff.z+rz*w);
        glTexCoord2f(0,1);glVertex3f(puff.x-rx*w,puff.y+h,puff.z-rz*w);
    }
    glEnd();glPopAttrib();
}
