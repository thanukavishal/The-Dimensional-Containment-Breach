#include "PuzzleRenderer.h"
#include "JungleVegetation.h"
#include <cmath>
#include <cstdio>
#include <algorithm>

namespace {
constexpr float PI=3.14159265f;
void text(float x,float y,const char* value) {
    glRasterPos2f(x,y);
    for(const char* p=value;*p;++p) glutBitmapCharacter(GLUT_BITMAP_HELVETICA_12,*p);
}
void rectangle(float x,float y,float w,float h) {
    glBegin(GL_QUADS); glVertex2f(x,y); glVertex2f(x+w,y); glVertex2f(x+w,y+h); glVertex2f(x,y+h); glEnd();
}
void stone(float x,float y,float z,float w,float h,float d,GLuint texture) {
    GLfloat color[]={0.57f,0.59f,0.43f,1};
    GLfloat emission[]={0,0,0,1};
    glMaterialfv(GL_FRONT_AND_BACK,GL_AMBIENT_AND_DIFFUSE,color);
    glMaterialfv(GL_FRONT_AND_BACK,GL_EMISSION,emission);
    if(texture){ glEnable(GL_TEXTURE_2D); glBindTexture(GL_TEXTURE_2D,texture); }
    else glDisable(GL_TEXTURE_2D);
    // GLUT cubes have no texture coordinates; use the project's UV-mapped box instead.
    static Mesh box=Mesh::createCube(1);
    static MeshRenderer renderer;
    glPushMatrix(); glTranslatef(x,y,z); glScalef(w,h,d); renderer.renderSolid(box); glPopMatrix();
}
void worldGlyph(int symbol,float x,float y,float z,float size,float angle=0) {
    glPushMatrix(); glTranslatef(x,y,z); glScalef(size,size,size); glRotatef(angle,0,0,1);
    PuzzleRenderer::glyph(symbol); glPopMatrix();
}
}

void PuzzleRenderer::glyph(int symbol) {
    if(symbol==EntrancePuzzle::Sun) {
        glBegin(GL_LINE_LOOP);
        for(int i=0;i<32;++i){float a=i*2*PI/32; glVertex2f(0.23f*cosf(a),0.23f*sinf(a));} glEnd();
        glBegin(GL_LINES);
        for(int i=0;i<8;++i){float a=i*2*PI/8; glVertex2f(0.32f*cosf(a),0.32f*sinf(a)); glVertex2f(0.46f*cosf(a),0.46f*sinf(a));} glEnd();
    } else if(symbol==EntrancePuzzle::Moon) {
        glBegin(GL_LINE_STRIP);
        for(int i=0;i<=28;++i){float a=(60+i*240.0f/28)*PI/180; glVertex2f(0.43f*cosf(a),0.43f*sinf(a));}
        for(int i=0;i<=28;++i){float a=(-90-i*180.0f/28)*PI/180; glVertex2f(0.215f+0.29f*cosf(a),0.3724f*sinf(a));} glEnd();
    } else {
        for(int row=-1;row<=1;++row){glBegin(GL_LINE_STRIP);
            for(int i=0;i<=32;++i){float x=-0.45f+i*0.9f/32; glVertex2f(x,row*0.22f+0.07f*sinf(x*14));} glEnd();}
    }
}

void PuzzleRenderer::drawWorld(const EntrancePuzzle& puzzle,const TempleTextures& tex,bool wireframe) {
    glPushAttrib(GL_ALL_ATTRIB_BITS); glEnable(GL_NORMALIZE);
    glPolygonMode(GL_FRONT_AND_BACK,wireframe?GL_LINE:GL_FILL);
    GLuint texture=wireframe?0:tex.dais;
    // Right-hand lock pedestal, its three dials facing the approach.
    stone(4,0.25f,-7.3f,3.4f,0.5f,1.1f,texture);
    stone(4,1.35f,-7.3f,3.0f,2.2f,0.6f,texture);
    stone(4,2.55f,-7.3f,3.4f,0.25f,0.95f,texture);
    for(int i=0;i<3;++i){
        glDisable(GL_TEXTURE_2D);
        glPushMatrix(); glTranslatef(2.95f+i*1.05f,1.7f,-6.88f);
        glutSolidTorus(0.07,0.40,8,24); glPopMatrix();
    }
    // A readable, separate clue stela on the left side of the path.
    stone(-3.6f,1.25f,-3,3.1f,2.5f,0.55f,texture);
    glDisable(GL_LIGHTING); glDisable(GL_TEXTURE_2D); glLineWidth(2);
    glColor3f(0.87f,0.74f,0.39f);
    for(int i=0;i<3;++i) worldGlyph(EntrancePuzzle::solution[i],-4.55f+i*0.95f,1.7f,-2.71f,0.75f);
    if(puzzle.solved()) glColor3f(0.35f,1,0.65f); else glColor3f(0.92f,0.77f,0.38f);
    for(int i=0;i<3;++i) worldGlyph(puzzle.symbol(i),2.95f+i*1.05f,1.7f,-6.79f,0.70f,puzzle.angle(i));
    glPopAttrib();
}

void PuzzleRenderer::drawPanel(const EntrancePuzzle& puzzle,bool clue,int width,int height) {
    // Caller supplies orthographic HUD coordinates and restores OpenGL state.
    glColor4f(0,0,0,0.62f); rectangle(0,0,float(width),float(height));
    float scale=(std::min)(1.0f,(std::min)(width/700.0f,height/450.0f));
    glPushMatrix(); glTranslatef(width*0.5f,height*0.5f,0); glScalef(scale,scale,1);
    glColor4f(0.045f,0.075f,0.06f,0.98f); rectangle(-325,-170,650,340);
    glColor3f(0.91f,0.83f,0.58f);
    text(-290,133,clue?"WEATHERED INSCRIPTION":"THE THREE KEEPERS / Entrance lock");
    text(-290,105,clue?"Read the keepers from left to right. Match them on the stone lock.":"Align the three keepers, then press Enter to test the lock.");
    for(int i=0;i<3;++i){
        float x=-170.0f+i*170;
        glColor4f(!clue && puzzle.selected()==i?0.30f:0.12f,0.22f,0.16f,1); rectangle(x-65,-35,130,110);
        glColor3f(puzzle.solved()?0.4f:0.95f,0.86f,0.55f);
        glPushMatrix(); glTranslatef(x,22,0); glScalef(74,74,1); glLineWidth(2);
        if(!clue) glRotatef(puzzle.angle(i),0,0,1);
        glyph(clue?EntrancePuzzle::solution[i]:puzzle.symbol(i)); glPopMatrix();
        char label[40]; std::snprintf(label,sizeof(label),"%d  %s",i+1,EntrancePuzzle::name(clue?EntrancePuzzle::solution[i]:puzzle.symbol(i)));
        text(x-34,-57,label);
    }
    glColor3f(0.88f,0.91f,0.80f);
    if(clue) text(-290,-100,"The sun leads. The moon follows. The river carries them home.");
    else if(puzzle.solved()) text(-290,-100,"The seal is released. Close this panel and enter through the door.");
    else if(puzzle.result()==EntrancePuzzle::Result::Incorrect) text(-290,-100,"The seal holds. Check the inscription beside the path and try again.");
    else text(-290,-100,"Left/Right or 1-3: select    Up/Down or Space: rotate    Enter: test");
    text(-290,-140,"Backspace or Esc: return to exploring");
    glPopMatrix();
}

namespace {
void channel(int mask,float length) {
    const float dx[]={0,1,0,-1},dy[]={1,0,-1,0};
    glBegin(GL_LINES);
    for(int port=0;port<4;++port) if(mask&(1<<port)) {
        glVertex2f(0,0); glVertex2f(dx[port]*length,dy[port]*length);
    }
    glEnd();
}
}

void PuzzleRenderer::drawEscapeWorld(const EscapePuzzle& puzzle,bool revealed,bool wireframe) {
    glPushAttrib(GL_ALL_ATTRIB_BITS);
    glDisable(GL_TEXTURE_2D); glEnable(GL_NORMALIZE);
    glPolygonMode(GL_FRONT_AND_BACK,wireframe?GL_LINE:GL_FILL);
    static JungleVegetation podiumGrass[2];
    static bool grassBuilt=false;
    static GLuint grassLists[2][2]={};
    if(!grassBuilt) {
        for(int state=0;state<2;++state) {
            std::vector<JungleVegetation::FloorPlant> plants;
            // Side/back clusters leave the stone cap and its exposed rune readable.
            for(int i=0;i<13;++i) {
                float angle=-0.35f+i*(PI+0.7f)/12;
                float radius=0.88f+0.08f*sinf(i*4.7f);
                plants.push_back({state?4:3,9.4f+cosf(angle)*radius,0,9.4f+sinf(angle)*radius,
                    1.65f+0.38f*(0.5f+0.5f*sinf(i*3.7f)),angle,i*71+913});
            }
            podiumGrass[state].initFloorPlants(plants);
        }
        grassBuilt=true;
    }
    GLuint& grassList=grassLists[revealed?1:0][wireframe?1:0];
    if(!grassList) {grassList=glGenLists(1);if(grassList){glNewList(grassList,GL_COMPILE);podiumGrass[revealed?1:0].draw();glEndList();}}
    if(grassList) glCallList(grassList);else podiumGrass[revealed?1:0].draw();
    glDisable(GL_LIGHTING); glColor3f(puzzle.solved()?0.3f:0.4f,0.95f,0.85f);
    // A small exposed glow remains discoverable above the grass.
    glPushMatrix(); glTranslatef(9.4f,2.15f,9.4f); glutSolidSphere(0.075f,8,6); glPopMatrix();
    if(revealed) {
        glPushMatrix(); glTranslatef(9.4f,1.945f,9.4f); glRotatef(-90,1,0,0); glLineWidth(2);
        for(int tile=0;tile<9;++tile) {
            glPushMatrix(); glTranslatef((tile%3-1)*0.34f,(1-tile/3)*0.34f,0);
            channel(puzzle.mask(tile),0.15f); glPopMatrix();
        }
        glPopMatrix();
    }
    glPopAttrib();
}

void PuzzleRenderer::drawEscapePanel(const EscapePuzzle& puzzle,const TempleTrap& trap,int width,int height) {
    glColor4f(0,0,0,0.6f); rectangle(0,0,float(width),float(height));
    float scale=(std::min)(1.0f,(std::min)(width/740.0f,height/500.0f));
    glPushMatrix(); glTranslatef(width*0.5f,height*0.5f,0); glScalef(scale,scale,1);
    glColor4f(0.035f,0.065f,0.06f,0.98f); rectangle(-350,-225,700,450);
    glColor3f(0.9f,0.84f,0.6f); text(-320,193,"THE HIDDEN SPILLWAY / Emergency water channels");
    text(-320,169,"Connect the left INLET to the right DRAIN. Open ends must meet.");
    for(int tile=0;tile<9;++tile) {
        float x=(tile%3-1)*76.0f,y=35+(1-tile/3)*76.0f;
        glColor4f(tile==puzzle.selected()?0.27f:0.10f,0.23f,0.19f,1); rectangle(x-35,y-35,70,70);
        bool reached=puzzle.connected(tile);
        glColor3f(reached?0.22f:0.72f,reached?0.92f:0.70f,reached?0.97f:0.53f);
        glPushMatrix(); glTranslatef(x,y,0); glLineWidth(5); channel(puzzle.mask(tile),32); glPopMatrix();
        char number[3]; std::snprintf(number,sizeof(number),"%d",tile+1); text(x-30,y+21,number);
    }
    glLineWidth(4); glColor3f(0.22f,0.92f,0.97f);
    glBegin(GL_LINES); glVertex2f(-170,35); glVertex2f(-112,35);
    glVertex2f(112,35); glVertex2f(170,35); glEnd();
    text(-235,30,"INLET"); text(186,30,"DRAIN");
    glColor3f(0.87f,0.91f,0.81f);
    text(-320,-115,"Arrows: select tile    1-9: select directly    Space/Q: rotate");
    text(-320,-138,"Enter: release spillway    Backspace/Esc: return    Water keeps rising!");
    const char* message="Trace the cyan water route. Only a continuous path will release the seal.";
    if(trap.phase()==TempleTrap::Phase::Dormant) message="The mechanism is dormant. Its pressure seal responds to the central altar.";
    else if(trap.phase()==TempleTrap::Phase::Full) message="Chamber flooded. Starting a new expedition...";
    else if(puzzle.solved()) message="Spillway released! Water is draining and the doors are opening.";
    else if(puzzle.attempted()) message="The route leaks or misses the drain. Rotate the channels and try again.";
    text(-320,-174,message);
    char status[80]; std::snprintf(status,sizeof(status),"Health: %d%%   |   Mask: %s",int(ceilf(trap.healthFraction()*100)),trap.collected()?"collected":"on altar");
    text(-320,-203,status);
    glPopMatrix();
}
