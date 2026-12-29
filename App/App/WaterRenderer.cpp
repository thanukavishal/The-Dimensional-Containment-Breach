#include "WaterRenderer.h"
#include <glut.h>
#include <cmath>
#include <algorithm>
#include "MeshRenderer.h"

namespace {
constexpr float PI=3.14159265359f;
constexpr float SPOUT_LENGTH=1.45f;
constexpr float LIP_HEIGHT=5.20f;
float channelHeight(float u) {return 5.64f-(5.64f-LIP_HEIGHT)*u/SPOUT_LENGTH;}
Mesh makeSpout() {
    Mesh mesh;
    auto p=[](float u,float y,float v){return Vertex{u,y,v,u*0.8f,v*0.8f};};
    auto quad=[&](Vertex a,Vertex b,Vertex c,Vertex d) {
        int i=int(mesh.vertices.size());
        for(Vertex v:{a,b,c,d}) mesh.vertices.push_back(v);
        mesh.addFace({i,i+1,i+2});mesh.addFace({i,i+2,i+3});
    };
    // Tapered open channel, supported by a triangular stone wedge underneath.
    quad(p(0,5.64f,-0.38f),p(0,5.64f,0.38f),p(SPOUT_LENGTH,LIP_HEIGHT,0.14f),p(SPOUT_LENGTH,LIP_HEIGHT,-0.14f));
    quad(p(0,4.98f,0.46f),p(0,4.98f,-0.46f),p(SPOUT_LENGTH,5.10f,-0.22f),p(SPOUT_LENGTH,5.10f,0.22f));
    for(int side=-1;side<=1;side+=2) {
        float innerBack=side*0.38f,outerBack=side*0.46f,innerTip=side*0.14f,outerTip=side*0.22f;
        quad(p(0,5.64f,innerBack),p(SPOUT_LENGTH,LIP_HEIGHT,innerTip),p(SPOUT_LENGTH,5.36f,innerTip),p(0,5.86f,innerBack));
        quad(p(0,5.86f,innerBack),p(SPOUT_LENGTH,5.36f,innerTip),p(SPOUT_LENGTH,5.36f,outerTip),p(0,5.86f,outerBack));
        quad(p(0,5.86f,outerBack),p(SPOUT_LENGTH,5.36f,outerTip),p(SPOUT_LENGTH,5.10f,outerTip),p(0,4.98f,outerBack));
        quad(p(SPOUT_LENGTH,5.10f,innerTip),p(SPOUT_LENGTH,5.10f,outerTip),p(SPOUT_LENGTH,5.36f,outerTip),p(SPOUT_LENGTH,5.36f,innerTip));
    }
    quad(p(SPOUT_LENGTH,5.10f,-0.14f),p(SPOUT_LENGTH,LIP_HEIGHT,-0.14f),p(SPOUT_LENGTH,LIP_HEIGHT,0.14f),p(SPOUT_LENGTH,5.10f,0.14f));
    // Oval collar frames the dark intake at the wall without covering the wall texture.
    for(int i=0;i<32;++i) {
        float a=i*2*PI/32,b=(i+1)*2*PI/32;
        quad(p(0.035f,5.76f+0.12f*sinf(a),0.31f*cosf(a)),p(0.035f,5.76f+0.12f*sinf(b),0.31f*cosf(b)),
            p(0.035f,5.76f+0.19f*sinf(b),0.39f*cosf(b)),p(0.035f,5.76f+0.19f*sinf(a),0.39f*cosf(a)));
    }
    mesh.computeNormals();return mesh;
}
}

void WaterRenderer::drawSources(bool wireframe) {
    static Mesh spout=makeSpout();
    MeshRenderer renderer;
    glPushAttrib(GL_ALL_ATTRIB_BITS);glEnable(GL_NORMALIZE);glDisable(GL_TEXTURE_2D);glDisable(GL_CULL_FACE);
    glLightModeli(GL_LIGHT_MODEL_TWO_SIDE,GL_TRUE);
    GLfloat stone[]={0.48f,0.46f,0.35f,1},specular[]={0.10f,0.10f,0.07f,1},black[]={0,0,0,1};
    glMaterialfv(GL_FRONT_AND_BACK,GL_AMBIENT_AND_DIFFUSE,stone);glMaterialfv(GL_FRONT_AND_BACK,GL_SPECULAR,specular);
    glMaterialfv(GL_FRONT_AND_BACK,GL_EMISSION,black);glMaterialf(GL_FRONT_AND_BACK,GL_SHININESS,9);
    for(int side=-1;side<=1;side+=2) for(int end=-1;end<=1;end+=2) {
        glPushMatrix();glTranslatef(side*12.8f,0,end*7.5f);if(side>0)glRotatef(180,0,1,0);
        if(wireframe)renderer.renderWireframe(spout);else renderer.renderSolid(spout);
        glPushAttrib(GL_ENABLE_BIT|GL_CURRENT_BIT);glDisable(GL_LIGHTING);glColor3f(0.025f,0.035f,0.028f);
        glPolygonMode(GL_FRONT_AND_BACK,wireframe?GL_LINE:GL_FILL);
        glBegin(GL_TRIANGLE_FAN);glVertex3f(0.026f,5.76f,0);
        for(int i=0;i<=32;++i){float a=i*2*PI/32;glVertex3f(0.026f,5.76f+0.12f*sinf(a),0.31f*cosf(a));}
        glEnd();glPopAttrib();glPopMatrix();
    }
    glPopAttrib();
}

void WaterRenderer::draw(const TempleTrap& trap,float time,bool wireframe) {
    glPushAttrib(GL_ALL_ATTRIB_BITS);
    glDisable(GL_TEXTURE_2D); glEnable(GL_DEPTH_TEST); glEnable(GL_NORMALIZE);
    if(trap.waterHeight()<=0) { glPopAttrib(); return; }
    glDisable(GL_LIGHTING); glDisable(GL_CULL_FACE);
    glEnable(GL_BLEND); glBlendFunc(GL_SRC_ALPHA,GL_ONE_MINUS_SRC_ALPHA);
    glDepthMask(GL_FALSE);
    glPolygonMode(GL_FRONT_AND_BACK,wireframe?GL_LINE:GL_FILL);
    float level=trap.waterHeight();
    // Surface is drawn after opaque scenery. Depth testing clips it against submerged geometry.
    const int cells=44;
    const float edge=12.77f;
    for(int row=0;row<cells;++row) {
        glBegin(GL_TRIANGLE_STRIP);
        for(int col=0;col<=cells;++col) for(int k=0;k<2;++k) {
            float x=-edge+2*edge*col/cells;
            float z=-edge+2*edge*(row+k)/cells;
            float ripple=sinf(x*1.6f+time*1.7f)*cosf(z*1.3f-time)*0.018f;
            glColor4f(0.06f,0.37f+ripple*2,0.43f+ripple,0.61f);
            glVertex3f(x,level+ripple,z);
        }
        glEnd();
    }
    // Water travels along the sloped trough before leaving the lip as a curved falling stream.
    if(level<5.66f && trap.phase()==TempleTrap::Phase::Flooding) {
        for(int side=-1;side<=1;side+=2) for(int end=-1;end<=1;end+=2) {
            float z=end*7.5f;
            glColor4f(0.27f,0.65f,0.73f,0.76f);
            glBegin(GL_QUAD_STRIP);
            float channelEnd=(std::min)(1.0f,(std::max)(0.0f,(5.66f-level)/0.44f));
            for(int i=0;i<=24;++i) {
                float t=channelEnd*i/24,u=t*SPOUT_LENGTH,y=channelHeight(u)+0.02f;
                float wobble=0.018f*sinf(u*10-time*4),width=0.21f-0.13f*t;
                glVertex3f(side*(12.8f-u),y,z+wobble-width);glVertex3f(side*(12.8f-u),y,z+wobble+width);
            }
            glEnd();
            if(level>=LIP_HEIGHT+0.02f) continue;
            float duration=sqrtf((LIP_HEIGHT+0.02f-level)/4.9f);
            for(int face=0;face<7;++face) {
                float a=face*2*PI/7,b=(face+1)*2*PI/7;
                glColor4f(0.34f,0.72f,0.79f,0.36f);glBegin(GL_QUAD_STRIP);
                for(int i=0;i<=26;++i) {
                    float t=duration*i/26,u=SPOUT_LENGTH+0.48f*t;
                    float y=LIP_HEIGHT+0.02f-4.9f*t*t;
                    float radius=0.075f-0.015f*t+0.006f*sinf(t*24-time*7);
                    for(float angle:{a,b}) glVertex3f(side*(12.8f-u)+radius*cosf(angle),y,z+radius*sinf(angle));
                }
                glEnd();
            }
            if(!wireframe) for(int ring=0;ring<3;++ring) {
                float phase=fmodf(time*0.75f+ring/3.0f,1.0f),radius=0.10f+phase*0.42f;
                float x=side*(12.8f-SPOUT_LENGTH-0.48f*duration);
                glColor4f(0.53f,0.79f,0.83f,0.22f*(1-phase));glBegin(GL_LINE_LOOP);
                for(int i=0;i<28;++i){float a=i*2*PI/28;glVertex3f(x+radius*cosf(a),level+0.026f,z+radius*sinf(a));}
                glEnd();
            }
        }
    }
    glPopAttrib();
}
