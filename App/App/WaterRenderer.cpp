#include "WaterRenderer.h"
#include <glut.h>
#include <cmath>

void WaterRenderer::draw(const TempleTrap& trap,float time,bool wireframe) {
    glPushAttrib(GL_ALL_ATTRIB_BITS);
    glDisable(GL_TEXTURE_2D); glEnable(GL_DEPTH_TEST); glEnable(GL_NORMALIZE);
    // Four stone outlets embedded in the east/west walls.
    GLfloat stone[]={0.24f,0.29f,0.27f,1},black[]={0,0,0,1};
    glMaterialfv(GL_FRONT_AND_BACK,GL_AMBIENT_AND_DIFFUSE,stone);
    glMaterialfv(GL_FRONT_AND_BACK,GL_EMISSION,black);
    for(int side=-1;side<=1;side+=2) for(int end=-1;end<=1;end+=2) {
        glPushMatrix(); glTranslatef(side*12.65f,5.5f,end*7.5f); glScalef(0.45f,0.45f,0.9f);
        if(wireframe) glutWireCube(1); else glutSolidCube(1); glPopMatrix();
    }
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
    // Falling ribbons make the source of the rising water visible.
    if(level<5.35f && trap.phase()==TempleTrap::Phase::Flooding) {
        glColor4f(0.34f,0.72f,0.78f,0.65f);
        for(int side=-1;side<=1;side+=2) for(int end=-1;end<=1;end+=2) {
            float x=side*12.35f,z=end*7.5f;
            glBegin(GL_QUAD_STRIP);
            for(int i=0;i<=18;++i) {
                float y=level+(5.4f-level)*i/18;
                float wobble=0.04f*sinf(y*7-time*6);
                glVertex3f(x+wobble,y,z-0.24f); glVertex3f(x+wobble,y,z+0.24f);
            }
            glEnd();
        }
    }
    glPopAttrib();
}
