#include "JungleEnvironment.h"
#include <cmath>

namespace {
constexpr float PI = 3.14159265f;
void material(float r, float g, float b, GLuint texture = 0) {
    GLfloat diffuse[] = {r, g, b, 1};
    GLfloat specular[] = {0.06f, 0.06f, 0.06f, 1};
    GLfloat emission[] = {0, 0, 0, 1};
    glMaterialfv(GL_FRONT_AND_BACK, GL_AMBIENT_AND_DIFFUSE, diffuse);
    glMaterialfv(GL_FRONT_AND_BACK, GL_SPECULAR, specular);
    glMaterialfv(GL_FRONT_AND_BACK, GL_EMISSION, emission);
    glMaterialf(GL_FRONT_AND_BACK, GL_SHININESS, 8);
    if (texture) { glEnable(GL_TEXTURE_2D); glBindTexture(GL_TEXTURE_2D, texture); }
    else glDisable(GL_TEXTURE_2D);
}
}

void JungleEnvironment::init() {
    box = Mesh::createCube(1);
    ground = Mesh::createTexturedBox(64, 0.4f, 64, 18, 18);
    arch = Mesh::createArch(2.0f, 2.55f, 0.65f, 24);
    // Deterministic placement; a broad central approach stays clear.
    for (int i = 0; i < 82; ++i) {
        float x = -22.0f + float((i * 137 + 19) % 440) / 10.0f;
        float z = -18.0f + float((i * 97 + 31) % 420) / 10.0f;
        if (std::fabs(x) < 4.5f || (std::fabs(x) < 12.0f && z < -6.0f)) continue;
        if (x*x + (z-3)*(z-3) > 24*24) continue;
        trees.push_back({x, z, 0.85f + (i % 6) * 0.13f});
    }
}

bool JungleEnvironment::isPositionValid(float x, float z, float radius) const {
    float limit = 22.5f - radius;
    if (x*x + (z-3)*(z-3) > limit*limit) return false;
    // The facade is a scene boundary, including its doorway. E performs the crossing.
    if (z < -8.9f + radius) return false;
    // Puzzle pedestal and clue stela, expanded by the camera radius.
    if (x>2.3f-radius && x<5.7f+radius && z>-7.85f-radius && z<-6.75f+radius) return false;
    if (x>-5.15f-radius && x<-2.05f+radius && z>-3.275f-radius && z<-2.725f+radius) return false;
    for (const auto& tree : trees) {
        float dx = x-tree.x, dz = z-tree.z;
        float clearance = radius + 0.32f*tree.size;
        if (dx*dx + dz*dz < clearance*clearance) return false;
    }
    return true;
}

void JungleEnvironment::draw(MeshRenderer& renderer, const TempleTextures& tex, bool wireframe, float doorOpening) const {
    glPushAttrib(GL_ALL_ATTRIB_BITS);
    glEnable(GL_NORMALIZE);
    glPolygonMode(GL_FRONT_AND_BACK, wireframe ? GL_LINE : GL_FILL);
    auto cube = [&](float x, float y, float z, float sx, float sy, float sz) {
        glPushMatrix(); glTranslatef(x,y,z); glScalef(sx,sy,sz); renderer.renderSolid(box); glPopMatrix();
    };
    auto rock = [&](float x, float y, float z, float sx, float sy, float sz) {
        glPushMatrix(); glTranslatef(x,y,z); glScalef(sx,sy,sz); glutSolidSphere(1, 7, 5); glPopMatrix();
    };
    material(0.24f,0.34f,0.15f, wireframe ? 0 : tex.floor);
    glPushMatrix(); glTranslatef(0,-0.2f,0); renderer.renderSolid(ground); glPopMatrix();

    // Low-poly rocky ridgeline encloses the clearing; tree trunks supply local obstacles.
    for (int i=0; i<32; ++i) {
        float a = i*2*PI/32;
        float height = 4.5f + (i*7%5);
        material(0.27f+(i%3)*0.035f,0.31f,0.25f);
        rock(26*cosf(a),height*0.32f,3+26*sinf(a),4.8f,height,4.5f);
    }
    for (const auto& tree : trees) {
        glPushMatrix(); glTranslatef(tree.x,0,tree.z); glScalef(tree.size,tree.size,tree.size);
        material(0.24f,0.15f,0.07f);
        cube(0,2.9f,0,0.48f,5.8f,0.48f);
        // Buttress roots and overlapping angular canopy clusters.
        for(int j=0;j<3;++j) {
            glPushMatrix(); glRotatef(j*120.0f,0,1,0);
            cube(0.32f,0.22f,0,1.1f,0.44f,0.26f); glPopMatrix();
        }
        material(0.08f,0.25f,0.10f); rock(0,6.3f,0,2.35f,2.2f,2.1f);
        material(0.14f,0.34f,0.12f); rock(-1.15f,5.7f,0.55f,1.6f,1.4f,1.7f);
        material(0.18f,0.38f,0.13f); rock(0.9f,6.9f,-0.5f,1.6f,1.5f,1.5f);
        material(0.10f,0.27f,0.09f); rock(1,0.5f,1,1.1f,0.7f,0.95f);
        glPopMatrix();
    }
    // Broken stepping stones draw the eye from the spawn to the doorway.
    material(0.57f,0.53f,0.39f,wireframe ? 0 : tex.dais);
    for(int i=0;i<19;++i) cube(0.22f*sinf(i*1.7f),0.025f,17-i*1.35f,2.6f,0.07f,0.98f);

    // Tiered temple facade with an actual open arch and a lifting stone door.
    material(0.68f,0.68f,0.51f,wireframe ? 0 : tex.wall);
    cube(-6,3.5f,-12,8,7,6); cube(6,3.5f,-12,8,7,6);
    cube(0,7.0f,-12,21,1.0f,6.8f);
    cube(0,8.0f,-13,17,1.0f,6); cube(0,9,-14,12,1,5);
    cube(0,5.6f,-12,4,2,6);
    material(0.78f,0.73f,0.52f,wireframe ? 0 : tex.dais);
    glPushMatrix(); glTranslatef(0,2.6f,-8.85f); renderer.renderSolid(arch); glPopMatrix();
    cube(-2.28f,1.3f,-8.85f,0.55f,2.6f,0.65f); cube(2.28f,1.3f,-8.85f,0.55f,2.6f,0.65f);
    material(0.015f,0.025f,0.02f); cube(0,2.4f,-9.5f,4,4.8f,0.1f);
    material(0.62f,0.58f,0.40f,wireframe ? 0 : tex.door);
    cube(0,2.3f+doorOpening*5,-9.05f,3.85f,4.6f,0.25f);
    // Moss and hanging vines soften the stone silhouette.
    material(0.13f,0.31f,0.10f);
    for(int i=0;i<16;++i) {
        float x=-9.5f+i*1.25f;
        if (std::fabs(x)<2.7f) continue;
        cube(x,5.5f-(i%3)*0.4f,-8.91f,0.13f,2.5f+(i%3),0.15f);
        rock(x,7.5f,-9,0.8f,0.3f,0.65f);
    }
    glPopAttrib();
}
