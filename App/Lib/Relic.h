#pragma once
#ifndef __EMSCRIPTEN__
#include <windows.h>
#endif
#include <stdlib.h>
#include <glut.h>
#include "Mesh.h"
#include "MeshRenderer.h"

// ==============================================================================================
// Struct: RelicEmberParticle
// Purpose: Stores state for circular blue glowing fire embers rising from altar and spreading around mask.
// ==============================================================================================
struct RelicEmberParticle {
    float x, y, z;        // Position in world coordinates
    float startAngle;     // Initial radial trajectory angle
    float spreadRadius;   // Target radial spread radius as particle reaches mask height
    float vy;             // Upward vertical velocity
    float life;           // Elapsed lifetime in seconds
    float maxLife;        // Total lifespan
    float size;           // Particle billboard diameter
    float r, g, b, a;     // Color and alpha
};

class Relic {
public:
    // Constructor
    Relic();

    // Builds procedural meshes for the Mesoamerican mask, dual-rim rings, and particles.
    void init();
    void resetAnimation();

    // Advances the animation: rotates rings, floats relic, and simulates ember particles.
    void update(float speedMult = 1.0f, float dt = 0.016f);

    // Updates dedicated GL_LIGHT1 point light to illuminate the front of the mask & altar.
    void updateLight();

    // Draws the complete relic: rising circular embers, crafted rings, and the jade/gold mask.
    void draw(MeshRenderer& renderer, bool isWireframe, GLuint stoneTex = 0, GLuint goldTex = 0, bool maskCollected = false);

    float getFloatTimer() const { return floatTimer; }
    float getCurrentFloatingY() const;

    void setBaseY(float y) { relicBaseY = y; }
    float getBaseY() const { return relicBaseY; }

private:
    void renderMesh(MeshRenderer& renderer, const Mesh& mesh, bool isWireframe);

    // Material presets
    void setBronzeRelicMaterial(GLuint goldTex = 0, bool isWireframe = false);
    void setJadeRelicMaterial(GLuint stoneTex, bool isWireframe);
    void setAntiqueGoldMaterial(GLuint goldTex = 0, bool isWireframe = false);
    void setCoreEnergyMaterial(float pulse = 1.0f);
    void resetEmission();

    // Sub-component renderers
    void drawMesoamericanMask(MeshRenderer& renderer, bool isWireframe, GLuint stoneTex, GLuint goldTex, float pulse);
    void drawRings(MeshRenderer& renderer, bool isWireframe, GLuint goldTex, bool energized);
    void drawUnderParticles();
    void respawnEmber(RelicEmberParticle& p, bool randomLife = false);

    // Procedural Astrolabe Rings (Clean dual-rim bronze bands, no floating boxes)
    Mesh outerRingMainMesh; // Outer main ring
    Mesh outerRingRibMesh;  // Outer accent concentric rib
    Mesh innerRingMainMesh; // Inner main ring
    Mesh innerRingRibMesh;  // Inner accent concentric rib
    Mesh outerRingInnerTrim,innerRingOuterTrim;
    Mesh outerRingMarks,innerRingMarks,outerRingRunes,innerRingRunes;
    Mesh maskGoldDetails,maskEngravings,maskGem;

    // Mesoamerican / Aztec Carved Ritual Mask Meshes (matching reference)
    Mesh maskCoreMesh;          // Central jade face base plate
    Mesh maskBrowMesh;          // Heavy arched brow with center dip
    Mesh maskBrowDipMesh;       // Triangular brow center crest wedge
    Mesh maskForeheadCrestMesh; // Tall central teardrop / oval headdress crest
    Mesh maskCrestInlayMesh;    // Golden inner relief for the tall crest
    Mesh maskEarFlangeMesh;     // Stepped temple / ear ornaments on left & right
    Mesh maskEarSpoolMesh;      // Round ear spool medallions
    Mesh maskCheekCoilMesh;     // Curving cheek / jaw serpent contour coils
    Mesh maskNoseBridgeMesh;    // High prominent nose bridge
    Mesh maskNoseBulbMesh;      // Broad flared nose bulb & nostrils
    Mesh maskEyeSocketMesh;     // Carved almond eye socket frames
    Mesh maskMouthFrameMesh;    // Wide carved mouth frame
    Mesh maskToothMesh;         // Carved teeth
    Mesh maskChinPlinthMesh;    // Stepped vertical-fluted chin / beard plinth
    Mesh maskChinFluteMesh;     // Vertical grooved flutes on chin

    // Rotation angles for the 2 rings
    float rotRing1; // Outer ring (X axis)
    float rotRing3; // Inner ring (Diagonal axis)

    float ringSpeedMult;
    float floatTimer;
    float relicBaseY;

    // Glowing circular blue fire embers
    static const int NUM_EMBERS = 64;
    RelicEmberParticle embers[NUM_EMBERS];
};
