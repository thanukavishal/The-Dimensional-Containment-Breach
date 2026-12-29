#include "pch.h"
#include "Relic.h"
#include <glut.h>
#include <cmath>

#ifndef M_PI
#define M_PI 3.14159265358979323846
#endif

namespace {
void relicTriangle(Mesh& mesh,Vertex a,Vertex b,Vertex c) {
    int i=int(mesh.vertices.size());
    mesh.vertices.push_back(a);mesh.vertices.push_back(b);mesh.vertices.push_back(c);mesh.addFace({i,i+1,i+2});
}
Mesh carvedPlate(float w,float h,float d,float cut) {
    Mesh mesh;
    const float x[]={-w/2+cut,w/2-cut,w/2,w/2,w/2-cut,-w/2+cut,-w/2,-w/2};
    const float y[]={-h/2,-h/2,-h/2+cut,h/2-cut,h/2,h/2,h/2-cut,-h/2+cut};
    for(int i=0;i<8;++i) {
        int j=(i+1)%8;
        Vertex a={x[i]*0.91f,y[i]*0.94f,d/2,x[i]/w+0.5f,y[i]/h+0.5f};
        Vertex b={x[j]*0.91f,y[j]*0.94f,d/2,x[j]/w+0.5f,y[j]/h+0.5f};
        Vertex c={x[i],y[i],d/2-0.018f,a.u,a.v},e={x[j],y[j],d/2-0.018f,b.u,b.v};
        Vertex backA={x[i],y[i],-d/2,a.u,a.v},backB={x[j],y[j],-d/2,b.u,b.v};
        relicTriangle(mesh,{0,0,d/2,0.5f,0.5f},a,b);
        relicTriangle(mesh,a,c,e);relicTriangle(mesh,a,e,b);
        relicTriangle(mesh,c,backA,backB);relicTriangle(mesh,c,backB,e);
        relicTriangle(mesh,{0,0,-d/2,0.5f,0.5f},backB,backA);
    }
    mesh.computeNormals();return mesh;
}
Mesh astrolabeBand(float inner,float outer,float halfWidth,int segments) {
    Mesh mesh;
    for(int i=0;i<segments;++i) {
        float a=i*2*(float)M_PI/segments,b=(i+1)*2*(float)M_PI/segments;
        float u=i*6.0f/segments,v=(i+1)*6.0f/segments;
        Vertex p[8]={{inner*cosf(a),halfWidth,inner*sinf(a),u,0},{outer*cosf(a),halfWidth,outer*sinf(a),u,1},
            {outer*cosf(b),halfWidth,outer*sinf(b),v,1},{inner*cosf(b),halfWidth,inner*sinf(b),v,0},
            {inner*cosf(a),-halfWidth,inner*sinf(a),u,0},{outer*cosf(a),-halfWidth,outer*sinf(a),u,1},
            {outer*cosf(b),-halfWidth,outer*sinf(b),v,1},{inner*cosf(b),-halfWidth,inner*sinf(b),v,0}};
        relicTriangle(mesh,p[0],p[3],p[1]);relicTriangle(mesh,p[1],p[3],p[2]);
        relicTriangle(mesh,p[4],p[5],p[7]);relicTriangle(mesh,p[5],p[6],p[7]);
        relicTriangle(mesh,p[1],p[2],p[5]);relicTriangle(mesh,p[5],p[2],p[6]);
        relicTriangle(mesh,p[0],p[4],p[3]);relicTriangle(mesh,p[4],p[7],p[3]);
    }
    mesh.computeNormals();return mesh;
}
void ringStroke(Mesh& mesh,float radius,float a,float radialStart,float tangentStart,float radialEnd,float tangentEnd,float width,float height) {
    float dx=radialEnd-radialStart,dz=tangentEnd-tangentStart,len=std::hypot(dx,dz);
    if(len<0.00001f) return;
    float wx=-dz/len*width,wz=dx/len*width;
    auto point=[&](float r,float t) {return Vertex{(radius+r)*cosf(a)-t*sinf(a),height,(radius+r)*sinf(a)+t*cosf(a),0,0};};
    Vertex p=point(radialStart-wx,tangentStart-wz),q=point(radialEnd-wx,tangentEnd-wz);
    Vertex r=point(radialEnd+wx,tangentEnd+wz),s=point(radialStart+wx,tangentStart+wz);
    relicTriangle(mesh,p,q,r);relicTriangle(mesh,p,r,s);
}
void ringEngraving(Mesh& marks,Mesh& runes,float radius,float surface,int count) {
    marks=Mesh();runes=Mesh();
    for(int side=-1;side<=1;side+=2) for(int i=0;i<count;++i) {
        float a=i*2*(float)M_PI/count;
        float extent=i%4==0?0.045f:0.028f;
        ringStroke(marks,radius,a,-extent,0,extent,0,0.004f,side*surface);
        if(i%4==0) {
            float y=side*(surface+0.0015f);
            ringStroke(runes,radius,a,-0.027f,0.025f,0,0.047f,0.0035f,y);
            ringStroke(runes,radius,a,0,0.047f,0.027f,0.025f,0.0035f,y);
            if(i%8==0) ringStroke(runes,radius,a,0,0.025f,0,0.063f,0.0035f,y);
        }
    }
    marks.computeNormals();runes.computeNormals();
}
void faceStroke(Mesh& mesh,float x,float y,float ex,float ey,float z,float width) {
    float dx=ex-x,dy=ey-y,len=std::hypot(dx,dy);
    if(len<0.00001f) return;
    float wx=-dy/len*width,wy=dx/len*width;
    auto point=[&](float px,float py){return Vertex{px,py,z,px*3+0.5f,py*3+0.5f};};
    relicTriangle(mesh,point(x-wx,y-wy),point(ex-wx,ey-wy),point(ex+wx,ey+wy));
    relicTriangle(mesh,point(x-wx,y-wy),point(ex+wx,ey+wy),point(x+wx,y+wy));
}
}

// ==============================================================================================
// Constructor: Relic::Relic
// Purpose: Sets initial state for all animation variables and particles.
// ==============================================================================================
Relic::Relic()
    : rotRing1(0.0f)       // Initial rotation of outer ring (degrees)
    , rotRing3(0.0f)       // Initial rotation of inner ring (degrees)
    , ringSpeedMult(1.0f)  // Default rotation speed multiplier
    , floatTimer(0.0f)     // Levitation timer starts at 0
    , relicBaseY(2.7f)     // Base floating altitude centered directly above the altar dais
{
}

// ==============================================================================================
// Method: Relic::init
// Purpose: Builds procedural meshes and initializes the circular blue fire embers.
// ==============================================================================================
void Relic::init() {
    // 1. Clean Astrolabe Rings (2 Rings with dual-rim profiles, NO floating boxes)
    outerRingMainMesh = astrolabeBand(1.415f,1.545f,0.045f,112);
    outerRingRibMesh  = Mesh::createTorus(0.022f, 1.55f, 44, 12);
    innerRingMainMesh = astrolabeBand(0.69f,0.79f,0.035f,88);
    innerRingRibMesh  = Mesh::createTorus(0.018f, 0.69f, 32, 12);
    outerRingInnerTrim=Mesh::createTorus(0.012f,1.416f,64,8);
    innerRingOuterTrim=Mesh::createTorus(0.012f,0.791f,48,8);
    ringEngraving(outerRingMarks,outerRingRunes,1.48f,0.046f,64);
    ringEngraving(innerRingMarks,innerRingRunes,0.74f,0.036f,40);

    // 2. Mesoamerican / Aztec Carved Ritual Mask Meshes (matching reference photo)
    maskCoreMesh          = carvedPlate(0.58f,0.72f,0.24f,0.065f);
    maskBrowMesh          = Mesh::createTexturedBox(0.54f, 0.11f, 0.12f, 1.0f, 1.0f); // Arched heavy brow
    maskBrowDipMesh       = Mesh::createTexturedBox(0.12f, 0.12f, 0.12f, 1.0f, 1.0f); // Center dip between brows
    maskForeheadCrestMesh = carvedPlate(0.18f,0.38f,0.08f,0.045f);
    maskCrestInlayMesh    = Mesh::createTexturedBox(0.10f, 0.28f, 0.06f, 1.0f, 1.0f); // Golden inner relief
    maskEarFlangeMesh     = Mesh::createTexturedBox(0.16f, 0.46f, 0.14f, 1.0f, 1.0f); // Stepped temple / ear ornaments
    maskEarSpoolMesh      = Mesh::createTorus(0.025f, 0.075f, 16, 12);                // Circular ear spool medallions
    maskCheekCoilMesh     = Mesh::createTexturedBox(0.10f, 0.26f, 0.14f, 1.0f, 1.0f); // Curved jaw serpent coils
    maskNoseBridgeMesh    = carvedPlate(0.10f,0.22f,0.14f,0.021f);
    maskNoseBulbMesh      = carvedPlate(0.18f,0.11f,0.15f,0.026f);
    maskEyeSocketMesh     = Mesh::createTorus(0.024f, 0.085f, 16, 12);                // Carved almond eye sockets
    maskMouthFrameMesh    = Mesh::createTexturedBox(0.38f, 0.16f, 0.07f, 1.0f, 1.0f); // Wide carved mouth opening
    maskToothMesh         = Mesh::createTexturedBox(0.045f, 0.045f, 0.035f, 1.0f, 1.0f);// Carved teeth
    maskChinPlinthMesh    = Mesh::createTexturedBox(0.30f, 0.20f, 0.18f, 1.0f, 1.0f); // Stepped tapering chin plinth
    maskChinFluteMesh     = Mesh::createTexturedBox(0.05f, 0.18f, 0.04f, 1.0f, 1.0f); // Vertical grooved flutes on chin
    maskGoldDetails=Mesh();maskEngravings=Mesh();
    for(int side=-1;side<=1;side+=2) {
        faceStroke(maskGoldDetails,side*0.205f,0.225f,side*0.08f,0.245f,0.197f,0.008f);
        faceStroke(maskGoldDetails,side*0.222f,-0.11f,side*0.235f,-0.265f,0.199f,0.007f);
        faceStroke(maskGoldDetails,side*0.235f,-0.265f,side*0.13f,-0.325f,0.165f,0.007f);
        for(int mark=0;mark<4;++mark) {
            float y=-0.14f+mark*0.085f;
            faceStroke(maskEngravings,side*0.345f,y,side*0.39f,y+0.028f,0.116f,0.004f);
        }
    }
    maskGoldDetails.computeNormals();maskEngravings.computeNormals();
    maskGem=Mesh();
    Vertex tip={0,0.51f,0.165f,0.5f,0.5f};
    Vertex rim[]={{0,0.555f,0.144f,0.5f,1},{-0.024f,0.51f,0.144f,0,0.5f},{0,0.465f,0.144f,0.5f,0},{0.024f,0.51f,0.144f,1,0.5f}};
    for(int i=0;i<4;++i) relicTriangle(maskGem,tip,rim[i],rim[(i+1)%4]);
    maskGem.computeNormals();

    resetAnimation();
}

void Relic::resetAnimation() {
    rotRing1=0;rotRing3=0;floatTimer=0;ringSpeedMult=1;
    // Restart only animation/particles; keep the generated geometry and textures.
    for (int i = 0; i < NUM_EMBERS; ++i) {
        respawnEmber(embers[i], true);
    }
}

// ==============================================================================================
// Method: Relic::getCurrentFloatingY
// ==============================================================================================
float Relic::getCurrentFloatingY() const {
    return relicBaseY + sinf(floatTimer) * 0.20f;
}

// ==============================================================================================
// Method: Relic::respawnEmber
// Purpose: Resets an ember at the altar base, setting up an upward and outward spreading trajectory.
// ==============================================================================================
void Relic::respawnEmber(RelicEmberParticle& p, bool randomLife) {
    p.startAngle = ((float)rand() / (float)RAND_MAX) * 2.0f * (float)M_PI;
    // Outer radial spread as particle rises past the mask
    p.spreadRadius = 0.55f + ((float)rand() / (float)RAND_MAX) * 0.45f;

    // Start clustered near bottom center on altar top (Y = 1.40m)
    float baseRad = ((float)rand() / (float)RAND_MAX) * 0.15f;
    p.x = cosf(p.startAngle) * baseRad;
    p.y = 1.42f + ((float)rand() / (float)RAND_MAX) * 0.08f;
    p.z = sinf(p.startAngle) * baseRad;

    // Upward velocity
    p.vy = 0.42f + ((float)rand() / (float)RAND_MAX) * 0.32f;

    p.maxLife = 1.8f + ((float)rand() / (float)RAND_MAX) * 1.0f;
    p.life = randomLife ? (((float)rand() / (float)RAND_MAX) * p.maxLife) : 0.0f;

    p.size = 0.08f + ((float)rand() / (float)RAND_MAX) * 0.06f;

    p.r = 0.15f;
    p.g = 0.75f;
    p.b = 1.0f;
    p.a = 0.0f;
}

// ==============================================================================================
// Method: Relic::update
// Purpose: Rotates rings, floats relic, and animates circular blue embers spreading around mask.
// ==============================================================================================
void Relic::update(float speedMult, float dt) {
    if (dt <= 0.0f) dt = 0.016f;
    if (dt > 0.1f) dt = 0.1f;

    // Rings rotation
    rotRing1 = fmodf(rotRing1+0.28f*speedMult+360.0f,360.0f);
    rotRing3 = fmodf(rotRing3-0.42f*speedMult+360.0f,360.0f);

    floatTimer += 0.018f * speedMult;

    // Update circular blue ember particles
    for (int i = 0; i < NUM_EMBERS; ++i) {
        RelicEmberParticle& p = embers[i];
        p.life += dt;
        if (p.life >= p.maxLife) {
            respawnEmber(p, false);
        }
        else {
            float progress = p.life / p.maxLife;

            // Rises from altar base upward toward and around the mask
            p.y = 1.42f + p.vy * p.life;

            // As particles rise, they spread outward radially from center in a cone around the mask
            float spreadT = powf(progress, 1.25f);
            float currentRad = 0.15f + (p.spreadRadius - 0.15f) * spreadT;

            // Swirl slightly around vertical axis as they rise
            float curAngle = p.startAngle + p.life * 0.65f;
            p.x = cosf(curAngle) * currentRad + 0.015f * sinf(p.life * 10.0f + i);
            p.z = sinf(curAngle) * currentRad + 0.015f * cosf(p.life * 10.0f + i);

            // Mythic blue fire color gradient
            p.r = 0.12f + 0.22f * progress;
            p.g = 0.80f * (1.0f - progress * 0.55f);
            p.b = 1.0f;

            // Smooth alpha curve: fade in quickly from bottom, sustain around mask, fade at top
            if (progress < 0.18f) {
                p.a = (progress / 0.18f) * 0.85f;
            }
            else {
                p.a = (1.0f - progress) * 0.85f;
            }
        }
    }
}

// ==============================================================================================
// Method: Relic::updateLight
// Purpose: Configures dedicated GL_LIGHT1 positioned to illuminate the front face of the mask.
// ==============================================================================================
void Relic::updateLight() {
    float curY = getCurrentFloatingY();
    float pulse = 0.85f + 0.15f * sinf(floatTimer * 3.0f);

    // Light placed in front of mask to highlight jade relief, golden nose, and specular contours
    GLfloat lightPos[] = { 0.0f, curY + 0.18f, 1.35f, 1.0f };
    GLfloat lightDiffuse[] = { 0.52f * pulse, 0.78f * pulse, 0.95f * pulse, 1.0f };
    GLfloat lightAmbient[] = { 0.22f, 0.26f, 0.28f, 1.0f };
    GLfloat lightSpecular[] = { 0.65f * pulse, 0.80f * pulse, 0.95f * pulse, 1.0f };

    glLightfv(GL_LIGHT1, GL_POSITION, lightPos);
    glLightfv(GL_LIGHT1, GL_DIFFUSE, lightDiffuse);
    glLightfv(GL_LIGHT1, GL_AMBIENT, lightAmbient);
    glLightfv(GL_LIGHT1, GL_SPECULAR, lightSpecular);

    glLightf(GL_LIGHT1, GL_CONSTANT_ATTENUATION, 0.90f);
    glLightf(GL_LIGHT1, GL_LINEAR_ATTENUATION, 0.14f);
    glLightf(GL_LIGHT1, GL_QUADRATIC_ATTENUATION, 0.02f);
}

// ==============================================================================================
// Method: Relic::renderMesh
// ==============================================================================================
void Relic::renderMesh(MeshRenderer& renderer, const Mesh& mesh, bool isWireframe) {
    if (isWireframe) {
        renderer.renderWireframe(mesh);
    }
    else {
        renderer.renderSolid(mesh);
    }
}

// ==============================================================================================
// Material Setups
// ==============================================================================================
void Relic::setBronzeRelicMaterial(GLuint goldTex, bool isWireframe) {
    if (!isWireframe && goldTex != 0) {
        glEnable(GL_TEXTURE_2D);
        glBindTexture(GL_TEXTURE_2D, goldTex);
        glTexEnvf(GL_TEXTURE_ENV, GL_TEXTURE_ENV_MODE, GL_MODULATE);
    }
    else {
        glDisable(GL_TEXTURE_2D);
    }
    GLfloat bronzeAmbient[]  = { 0.35f, 0.28f, 0.14f, 1.0f };
    GLfloat bronzeDiffuse[]  = { 0.95f, 0.80f, 0.38f, 1.0f };
    GLfloat bronzeSpecular[] = { 0.98f, 0.90f, 0.65f, 1.0f };
    glMaterialfv(GL_FRONT, GL_AMBIENT, bronzeAmbient);
    glMaterialfv(GL_FRONT, GL_DIFFUSE, bronzeDiffuse);
    glMaterialfv(GL_FRONT, GL_SPECULAR, bronzeSpecular);
    glMaterialf(GL_FRONT, GL_SHININESS, 68.0f);
}

void Relic::setJadeRelicMaterial(GLuint stoneTex, bool isWireframe) {
    if (!isWireframe && stoneTex != 0) {
        glEnable(GL_TEXTURE_2D);
        glBindTexture(GL_TEXTURE_2D, stoneTex);
        glTexEnvf(GL_TEXTURE_ENV, GL_TEXTURE_ENV_MODE, GL_MODULATE);
    }
    else {
        glDisable(GL_TEXTURE_2D);
    }

    // Carved Mesoamerican teal/jade stone material
    GLfloat jadeAmbient[]  = { 0.16f, 0.32f, 0.28f, 1.0f };
    GLfloat jadeDiffuse[]  = { 0.28f, 0.58f, 0.50f, 1.0f };
    GLfloat jadeSpecular[] = { 0.25f, 0.38f, 0.35f, 1.0f };
    glMaterialfv(GL_FRONT, GL_AMBIENT, jadeAmbient);
    glMaterialfv(GL_FRONT, GL_DIFFUSE, jadeDiffuse);
    glMaterialfv(GL_FRONT, GL_SPECULAR, jadeSpecular);
    glMaterialf(GL_FRONT, GL_SHININESS, 28.0f);
}

void Relic::setAntiqueGoldMaterial(GLuint goldTex, bool isWireframe) {
    if (!isWireframe && goldTex != 0) {
        glEnable(GL_TEXTURE_2D);
        glBindTexture(GL_TEXTURE_2D, goldTex);
        glTexEnvf(GL_TEXTURE_ENV, GL_TEXTURE_ENV_MODE, GL_MODULATE);
    }
    else {
        glDisable(GL_TEXTURE_2D);
    }
    GLfloat goldAmbient[]  = { 0.38f, 0.32f, 0.16f, 1.0f };
    GLfloat goldDiffuse[]  = { 0.92f, 0.80f, 0.42f, 1.0f };
    GLfloat goldSpecular[] = { 0.95f, 0.88f, 0.55f, 1.0f };
    glMaterialfv(GL_FRONT, GL_AMBIENT, goldAmbient);
    glMaterialfv(GL_FRONT, GL_DIFFUSE, goldDiffuse);
    glMaterialfv(GL_FRONT, GL_SPECULAR, goldSpecular);
    glMaterialf(GL_FRONT, GL_SHININESS, 60.0f);
}

void Relic::setCoreEnergyMaterial(float pulse) {
    glDisable(GL_TEXTURE_2D);
    GLfloat coreAmbient[]  = { 0.08f * pulse, 0.40f * pulse, 0.55f * pulse, 1.0f };
    GLfloat coreDiffuse[]  = { 0.20f * pulse, 0.80f * pulse, 1.00f * pulse, 1.0f };
    GLfloat coreSpecular[] = { 0.90f, 1.00f, 1.00f, 1.0f };
    GLfloat coreEmission[] = { 0.22f * pulse, 0.82f * pulse, 1.00f * pulse, 1.0f };
    glMaterialfv(GL_FRONT, GL_AMBIENT, coreAmbient);
    glMaterialfv(GL_FRONT, GL_DIFFUSE, coreDiffuse);
    glMaterialfv(GL_FRONT, GL_SPECULAR, coreSpecular);
    glMaterialfv(GL_FRONT, GL_EMISSION, coreEmission);
    glMaterialf(GL_FRONT, GL_SHININESS, 96.0f);
}

void Relic::resetEmission() {
    GLfloat noEmission[] = { 0.0f, 0.0f, 0.0f, 1.0f };
    glMaterialfv(GL_FRONT, GL_EMISSION, noEmission);
}

// ==============================================================================================
// Method: Relic::drawRings
// Purpose: Renders the 2 clean rotating astrolabe rings without any floating box clasps.
// ==============================================================================================
void Relic::drawRings(MeshRenderer& renderer, bool isWireframe, GLuint goldTex,bool energized) {
    auto assembly=[&](const Mesh& band,const Mesh& rib,const Mesh& trim,const Mesh& marks,const Mesh& runes,float radius,float surface) {
        setBronzeRelicMaterial(goldTex,isWireframe);resetEmission();
        renderMesh(renderer,band,isWireframe);renderMesh(renderer,rib,isWireframe);renderMesh(renderer,trim,isWireframe);
        glPushAttrib(GL_ALL_ATTRIB_BITS);
        glDisable(GL_TEXTURE_2D);glDisable(GL_LIGHTING);glDisable(GL_CULL_FACE);
        glColor3f(0.095f,0.13f,0.105f);renderMesh(renderer,marks,isWireframe);
        float pulse=energized?(0.34f+0.08f*sinf(floatTimer*1.3f)):0.10f;
        glColor3f(0.10f,pulse*0.84f,pulse);renderMesh(renderer,runes,isWireframe);
        if(energized && !isWireframe) {
            // A pair of tiny lights tracks around the engraved band, attached to its surface.
            for(int i=0;i<2;++i) {
                float a=floatTimer*0.42f+i*(float)M_PI;
                glPushMatrix();glTranslatef(radius*cosf(a),surface+0.008f,radius*sinf(a));
                glColor3f(0.20f,0.66f,0.74f);glutSolidSphere(0.013f,8,6);glPopMatrix();
            }
        }
        glPopAttrib();
    };
    glPushMatrix();glRotatef(rotRing1,1,0,0);glRotatef(floatTimer*4,0,1,0);
    assembly(outerRingMainMesh,outerRingRibMesh,outerRingInnerTrim,outerRingMarks,outerRingRunes,1.48f,0.046f);
    glPopMatrix();
    glPushMatrix();glRotatef(rotRing3,0.707f,0,0.707f);glRotatef(-floatTimer*6,0,1,0);
    assembly(innerRingMainMesh,innerRingRibMesh,innerRingOuterTrim,innerRingMarks,innerRingRunes,0.74f,0.036f);
    glPopMatrix();
}

// ==============================================================================================
// Method: Relic::drawMesoamericanMask
// Purpose: Renders the ornate Mesoamerican / Aztec jade and gold carved ritual mask
//          matching the reference image, complete with intense cyan eye glows.
// ==============================================================================================
void Relic::drawMesoamericanMask(MeshRenderer& renderer, bool isWireframe, GLuint stoneTex, GLuint goldTex, float pulse) {
    // ------------------------------------------------------------------------------------------
    // A. JADE STONE COMPONENTS
    // ------------------------------------------------------------------------------------------
    setJadeRelicMaterial(stoneTex, isWireframe);

    // 1. Core Jade Face Base Plate
    renderMesh(renderer, maskCoreMesh, isWireframe);

    // 2. Stepped Ear Flanges / Temple Blocks (left and right)
    for (int side = -1; side <= 1; side += 2) {
        glPushMatrix();
        glTranslatef(side * 0.36f, 0.02f, 0.04f);
        renderMesh(renderer, maskEarFlangeMesh, isWireframe);
        glPopMatrix();
    }

    // 3. Tall Central Headdress Crest (Mesoamerican oval shield)
    glPushMatrix();
    glTranslatef(0.0f, 0.46f, 0.06f);
    glRotatef(-6.0f, 1.0f, 0.0f, 0.0f);
    renderMesh(renderer, maskForeheadCrestMesh, isWireframe);

    // Inner Golden Inlay of the Crest (textured with gold.jpg)
    setAntiqueGoldMaterial(goldTex, isWireframe);
    glTranslatef(0.0f, 0.02f, 0.045f);
    renderMesh(renderer, maskCrestInlayMesh, isWireframe);
    glPopMatrix();

    // 4. Ear Spool / Serpent Coils (Upper outer medallions, textured with gold.jpg)
    setAntiqueGoldMaterial(goldTex, isWireframe);
    for (int side = -1; side <= 1; side += 2) {
        glPushMatrix();
        glTranslatef(side * 0.36f, 0.12f, 0.14f);
        glRotatef(90,1,0,0);
        renderMesh(renderer, maskEarSpoolMesh, isWireframe);
        glPopMatrix();
    }

    // 5. Arched Heavy Mesoamerican Brow (with center dip)
    setJadeRelicMaterial(stoneTex, isWireframe);
    glPushMatrix();
    glTranslatef(0.0f, 0.16f, 0.13f);
    renderMesh(renderer, maskBrowMesh, isWireframe);

    // Center V dip between the brows
    glTranslatef(0.0f, -0.06f, 0.01f);
    renderMesh(renderer, maskBrowDipMesh, isWireframe);
    glPopMatrix();

    // 6. Curving Cheek / Jaw Relief Coils
    for (int side = -1; side <= 1; side += 2) {
        glPushMatrix();
        glTranslatef(side * 0.24f, -0.16f, 0.11f);
        glRotatef(side * -18.0f, 0.0f, 1.0f, 0.0f);
        renderMesh(renderer, maskCheekCoilMesh, isWireframe);
        glPopMatrix();
    }

    // 7. Wide Carved Mouth Frame & Cavity
    glPushMatrix();
    glTranslatef(0.0f, -0.18f, 0.13f);
    renderMesh(renderer, maskMouthFrameMesh, isWireframe);

    // Double Row of Carved Teeth in Antique Gold (textured with gold.jpg)
    setAntiqueGoldMaterial(goldTex, isWireframe);
    for (int t = -2; t <= 1; ++t) {
        float tx = (t + 0.5f) * 0.075f;
        // Upper row of teeth
        glPushMatrix();
        glTranslatef(tx, 0.038f, 0.035f);
        renderMesh(renderer, maskToothMesh, isWireframe);
        glPopMatrix();

        // Lower row of teeth
        glPushMatrix();
        glTranslatef(tx, -0.038f, 0.035f);
        renderMesh(renderer, maskToothMesh, isWireframe);
        glPopMatrix();
    }
    glPopMatrix();

    // 8. Stepped Chin / Beard Plinth with Vertical Flutes
    setJadeRelicMaterial(stoneTex, isWireframe);
    glPushMatrix();
    glTranslatef(0.0f, -0.42f, 0.06f);
    glRotatef(-10.0f, 1.0f, 0.0f, 0.0f);
    renderMesh(renderer, maskChinPlinthMesh, isWireframe);

    // 3 Vertical relief flutes on the chin plinth (textured with gold.jpg)
    setAntiqueGoldMaterial(goldTex, isWireframe);
    for (int f = -1; f <= 1; ++f) {
        glPushMatrix();
        glTranslatef(f * 0.08f, 0.01f, 0.095f);
        renderMesh(renderer, maskChinFluteMesh, isWireframe);
        glPopMatrix();
    }
    glPopMatrix();

    // ------------------------------------------------------------------------------------------
    // B. PROMINENT SCULPTED MESOAMERICAN NOSE (Textured with gold.jpg)
    // ------------------------------------------------------------------------------------------
    setAntiqueGoldMaterial(goldTex, isWireframe);

    // High nose bridge
    glPushMatrix();
    glTranslatef(0.0f, 0.04f, 0.17f);
    glRotatef(8.0f, 1.0f, 0.0f, 0.0f);
    renderMesh(renderer, maskNoseBridgeMesh, isWireframe);
    glPopMatrix();

    // Broad flared nose bulb & nostrils
    glPushMatrix();
    glTranslatef(0.0f, -0.06f, 0.19f);
    renderMesh(renderer, maskNoseBulbMesh, isWireframe);
    glPopMatrix();

    // Raised filigree uses the original gold texture, just like the existing nose and teeth.
    setAntiqueGoldMaterial(goldTex,isWireframe);
    renderMesh(renderer,maskGoldDetails,isWireframe);
    glPushAttrib(GL_ALL_ATTRIB_BITS);
    glDisable(GL_TEXTURE_2D);
    GLfloat grooves[]={0.055f,0.105f,0.085f,1};
    glMaterialfv(GL_FRONT_AND_BACK,GL_AMBIENT_AND_DIFFUSE,grooves);
    renderMesh(renderer,maskEngravings,isWireframe);
    glPopAttrib();
    setCoreEnergyMaterial(0.20f+0.05f*sinf(floatTimer*1.6f));
    renderMesh(renderer,maskGem,isWireframe);resetEmission();

    // ------------------------------------------------------------------------------------------
    // C. CARVED ALMOND EYE SOCKETS & INTENSE CYAN EYE GLOWS
    // ------------------------------------------------------------------------------------------
    float mat[16];
    glGetFloatv(GL_MODELVIEW_MATRIX, mat);
    float rightX = mat[0], rightY = mat[4], rightZ = mat[8];
    float upX    = mat[1], upY    = mat[5], upZ    = mat[9];
    float rLen = sqrtf(rightX * rightX + rightY * rightY + rightZ * rightZ);
    if (rLen > 1e-4f) { rightX /= rLen; rightY /= rLen; rightZ /= rLen; }
    float uLen = sqrtf(upX * upX + upY * upY + upZ * upZ);
    if (uLen > 1e-4f) { upX /= uLen; upY /= uLen; upZ /= uLen; }

    for (int side = -1; side <= 1; side += 2) {
        glPushMatrix();
        glTranslatef(side * 0.17f, 0.10f, 0.14f);

        // Almond jade eye frame
        setJadeRelicMaterial(stoneTex, isWireframe);
        glPushMatrix();glRotatef(90,1,0,0);glScalef(1,1,0.62f);
        renderMesh(renderer, maskEyeSocketMesh, isWireframe);
        glPopMatrix();

        // 1. Solid glowing pupil core sphere inside socket
        setCoreEnergyMaterial(pulse*0.56f);
        glPushMatrix();
        glutSolidSphere(0.028,14,12);
        glPopMatrix();
        resetEmission();

        // 2. Restrained eye flare; keep the carved sockets and gold details readable.
        if(!isWireframe) {
        glDisable(GL_LIGHTING);
        glDisable(GL_TEXTURE_2D);
        glEnable(GL_BLEND);
        glBlendFunc(GL_SRC_ALPHA, GL_ONE);
        glDepthMask(GL_FALSE);

        float flareRadius = 0.075f + 0.008f * sinf(floatTimer * 1.6f);

        glBegin(GL_TRIANGLE_FAN);
        // Center vertex: full brightness & alpha
        glColor4f(0.20f * pulse, 0.85f * pulse, 1.0f * pulse, 0.25f * pulse);
        glVertex3f(0.0f, 0.0f, 0.02f);

        // Perimeter circle vertices: feathered alpha = 0.0 creates a smooth circular glow disc
        glColor4f(0.15f * pulse, 0.70f * pulse, 1.0f * pulse, 0.0f);
        const int FAN_SEGS = 12;
        for (int s = 0; s <= FAN_SEGS; ++s) {
            float ang = (float)s * (2.0f * (float)M_PI / (float)FAN_SEGS);
            float cx = cosf(ang) * flareRadius;
            float cy = sinf(ang) * flareRadius;
            glVertex3f(rightX * cx + upX * cy, rightY * cx + upY * cy, rightZ * cx + upZ * cy + 0.02f);
        }
        glEnd();

        glDepthMask(GL_TRUE);
        glDisable(GL_BLEND);
        glEnable(GL_LIGHTING);
        }

        glPopMatrix();
    }
}

// ==============================================================================================
// Method: Relic::drawUnderParticles
// Purpose: Renders circular glowing blue fire embers using camera-facing GL_TRIANGLE_FAN circles.
//          They rise from the altar base and spread outward around the floating mask.
// ==============================================================================================
void Relic::drawUnderParticles() {
    float mat[16];
    glGetFloatv(GL_MODELVIEW_MATRIX, mat);

    float rightX = mat[0], rightY = mat[4], rightZ = mat[8];
    float upX    = mat[1], upY    = mat[5], upZ    = mat[9];

    float rLen = sqrtf(rightX * rightX + rightY * rightY + rightZ * rightZ);
    if (rLen > 1e-4f) { rightX /= rLen; rightY /= rLen; rightZ /= rLen; }

    float uLen = sqrtf(upX * upX + upY * upY + upZ * upZ);
    if (uLen > 1e-4f) { upX /= uLen; upY /= uLen; upZ /= uLen; }

    glDisable(GL_LIGHTING);
    glDisable(GL_TEXTURE_2D);
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE);
    glDepthMask(GL_FALSE);

    const int CIRCLE_SEGS = 8; // 8-segment smooth circle fan for each ember

    for (int i = 0; i < NUM_EMBERS; ++i) {
        const RelicEmberParticle& p = embers[i];
        if (p.a <= 0.005f) continue;

        float rad = p.size * 0.5f;

        glBegin(GL_TRIANGLE_FAN);
        // Center vertex: bright core with full particle alpha
        glColor4f(p.r, p.g, p.b, p.a);
        glVertex3f(p.x, p.y, p.z);

        // Circumference vertices: soft feathered edge with 0 alpha (perfect glowing circle orb)
        glColor4f(p.r, p.g, p.b, 0.0f);
        for (int s = 0; s <= CIRCLE_SEGS; ++s) {
            float ang = (float)s * (2.0f * (float)M_PI / (float)CIRCLE_SEGS);
            float ox = cosf(ang) * rad;
            float oy = sinf(ang) * rad;

            glVertex3f(p.x + rightX * ox + upX * oy,
                       p.y + rightY * ox + upY * oy,
                       p.z + rightZ * ox + upZ * oy);
        }
        glEnd();
    }

    glDepthMask(GL_TRUE);
    glDisable(GL_BLEND);
    glEnable(GL_LIGHTING);
}

// ==============================================================================================
// Method: Relic::draw
// Purpose: Master draw call for the complete relic.
// ==============================================================================================
void Relic::draw(MeshRenderer& renderer, bool isWireframe, GLuint stoneTex, GLuint goldTex, bool maskCollected) {
    glPushAttrib(GL_ALL_ATTRIB_BITS);glEnable(GL_NORMALIZE);
    float floatingY = getCurrentFloatingY();
    float pulse = 0.85f + 0.15f * sinf(floatTimer * 3.0f);

    // 2. Draw floating relic assembly (rings + Mesoamerican mask)
    glPushMatrix();
    glTranslatef(0.0f, floatingY, 0.0f);

    // Draw the 2 clean dual-rim rings (textured with goldTex)
    drawRings(renderer, isWireframe, goldTex,!maskCollected);

    // Draw the Mesoamerican carved jade/gold ritual mask (textured with stoneTex and goldTex)
    if (!maskCollected) drawMesoamericanMask(renderer, isWireframe, stoneTex, goldTex, pulse);

    glPopMatrix();
    // Composite the transparent embers after opaque mask/ring geometry for correct occlusion.
    if(!maskCollected && !isWireframe) drawUnderParticles();
    glPopAttrib();
}
