#ifndef __EMSCRIPTEN__
#include <windows.h>
#endif
#include <stdlib.h>
#include <glut.h>
#ifdef __EMSCRIPTEN__
#include "WebPlatform.h"
#else
#include <SOIL2.h>
#endif
#include <stdio.h>
#include <cmath>

#include "Mesh.h"
#include "MeshRenderer.h"
#include "TempleRoom.h"
#include "Relic.h"
#include "Props.h"
#include "Camera.h"
#include "JungleEnvironment.h"
#include "SceneManager.h"
#include "EntrancePuzzle.h"
#include "PuzzleRenderer.h"
#include "TempleTrap.h"
#include "WaterRenderer.h"
#include "JungleAtmosphere.h"
#include "TempleAtmosphere.h"
#include "TempleVegetation.h"
#include "FloodShake.h"

MeshRenderer renderer;
TempleRoom templeRoom;
Relic relic;
Props props;
Camera camera(0.0f, 2.0f, 16.0f, 0.0f);
JungleEnvironment jungle;
JungleAtmosphere atmosphere;
TempleAtmosphere templeAtmosphere;
TempleVegetation templeVegetation;
SceneManager scenes;
EntrancePuzzle entrancePuzzle;
TempleTrap trap;
EscapePuzzle escapePuzzle;
bool podiumRevealed=false;
float waterTime=0;
FloodShake floodShake;
float respawnNotice=0;

bool nearMask() {
    return scenes.scene()==Scene::Interior && !trap.collected() && TempleTrap::nearAltar(camera.getX(),camera.getY(),camera.getZ());
}
enum class PuzzleView { None, Lock, Clue, Escape };
PuzzleView puzzleView = PuzzleView::None;

bool nearEscapePodium() {
    return scenes.scene()==Scene::Interior && EscapePuzzle::nearby(camera.getX(),camera.getY(),camera.getZ());
}

bool nearLock() {
    return scenes.scene()==Scene::Exterior && EntrancePuzzle::nearControls(camera.getX(),camera.getY(),camera.getZ());
}
bool nearClue() {
    return scenes.scene()==Scene::Exterior && EntrancePuzzle::nearClue(camera.getX(),camera.getY(),camera.getZ());
}
int windowWidth = 950, windowHeight = 700;
int lastUpdateTime = 0;

bool nearDoor() {
    if (scenes.scene() == Scene::Exterior)
        return JungleEnvironment::nearEntrance(camera.getX(), camera.getZ());
    return std::fabs(camera.getX()) < 1.7f && camera.getZ() > 10.7f;
}

void drawOverlay() {
    glPushAttrib(GL_ALL_ATTRIB_BITS);
    glDisable(GL_LIGHTING); glDisable(GL_TEXTURE_2D); glDisable(GL_DEPTH_TEST); glDisable(GL_FOG);
    glDisable(GL_CULL_FACE); glPolygonMode(GL_FRONT_AND_BACK, GL_FILL);
    glEnable(GL_BLEND); glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    glMatrixMode(GL_PROJECTION); glPushMatrix(); glLoadIdentity();
    gluOrtho2D(0, windowWidth, 0, windowHeight);
    glMatrixMode(GL_MODELVIEW); glPushMatrix(); glLoadIdentity();
    auto panel = [](float x, float y, float w, float h, float a) {
        glColor4f(0.015f,0.025f,0.02f,a); glBegin(GL_QUADS);
        glVertex2f(x,y); glVertex2f(x+w,y); glVertex2f(x+w,y+h); glVertex2f(x,y+h); glEnd();
    };
    auto text = [](float x, float y, const char* value) {
        glColor4f(0.88f,0.90f,0.75f,1); glRasterPos2f(x,y);
        for (const char* c=value; *c; ++c) glutBitmapCharacter(GLUT_BITMAP_HELVETICA_12,*c);
    };
    bool inside=scenes.scene()==Scene::Interior;
    if(inside && trap.waterHeight()>camera.getY()) {
        glColor4f(0.01f,0.20f,0.27f,0.40f);
        glBegin(GL_QUADS); glVertex2f(0,0); glVertex2f(float(windowWidth),0);
        glVertex2f(float(windowWidth),float(windowHeight)); glVertex2f(0,float(windowHeight)); glEnd();
    }
    panel(16,windowHeight-77.0f,410,61,0.72f);
    text(30,windowHeight-39.0f,scenes.scene()==Scene::Exterior ? "THE LOST SANCTUARY / Jungle approach" : "THE LOST SANCTUARY / Inner chamber");
    text(30,windowHeight-60.0f,inside?"WASD move | Arrows turn/fly | L light | M mist | Space wire":"WASD move | Arrows turn / altitude | M mist | Space wireframe");
    if (!scenes.busy()) {
        panel(16,18,410,38,0.72f);
        const char* prompt = scenes.scene()==Scene::Exterior ? "Follow the path. Look for the carved clue and stone lock." : "Explore the chamber. Return to the south doorway to leave.";
        if(nearDoor()) prompt=scenes.scene()==Scene::Interior ? "[E] Leave the temple" : (entrancePuzzle.solved()?"[E] Open the entrance and enter the temple":"Entrance sealed. Find the clue and align the three keepers.");
        if(nearLock()) prompt=entrancePuzzle.solved()?"[E] Inspect the unlocked stone seal":"[E] Examine the three-symbol entrance lock";
        if(nearClue()) prompt="[E] Read the weathered inscription";
        if(inside && trap.exitLocked()) prompt=nearDoor()?"The stone doors are sealed. The exit is blocked.":"Find the glowing mechanism hidden in the side alcove.";
        if(inside && trap.phase()==TempleTrap::Phase::Cleared) prompt=nearDoor()?"[E] Escape with the mask":"Spillway released. Return to the south doorway to escape.";
        if(nearEscapePodium()) prompt=podiumRevealed?"[E] Inspect the emergency spillway channels":"[E] Part the tall grass around the podium";
        if(nearMask()) prompt="[E] Take the ritual mask from the altar";
        if(!inside && respawnNotice>0) prompt="Chamber flooded. New expedition - find the entrance again.";
        text(30,33,prompt);
    }
    {
        panel(16,windowHeight-169.0f,410,82,0.84f);
        const char* status=inside?"EXPEDITION / Explore the chamber":"EXPEDITION / Jungle approach";
        if(trap.phase()==TempleTrap::Phase::Sealing) status="MASK ACQUIRED / The stone doors are closing!";
        if(trap.phase()==TempleTrap::Phase::Flooding) status="MASK ACQUIRED / Doors locked - find the spillway";
        if(trap.phase()==TempleTrap::Phase::Draining) status="SPILLWAY RELEASED / Draining - doors opening";
        if(trap.phase()==TempleTrap::Phase::Cleared) status="MASK SECURED / Chamber drained - exit open";
        text(30,windowHeight-110.0f,status);
        float health=trap.healthFraction();
        char healthStatus[80];
        snprintf(healthStatus,sizeof(healthStatus),"Health: %d%%%s",int(ceilf(health*100)),trap.collected()?"    |    R: new game":"");
        text(30,windowHeight-131.0f,healthStatus);
        glColor4f(0.08f,0.14f,0.15f,1); glBegin(GL_QUADS);
        glVertex2f(30,windowHeight-154.0f); glVertex2f(410,windowHeight-154.0f);
        glVertex2f(410,windowHeight-144.0f); glVertex2f(30,windowHeight-144.0f); glEnd();
        if(health<0.25f) glColor4f(0.85f,0.18f,0.12f,1);
        else if(health<0.55f) glColor4f(0.90f,0.61f,0.15f,1);
        else glColor4f(0.24f,0.73f,0.39f,1);
        glBegin(GL_QUADS);
        float right=30+380*health;
        glVertex2f(30,windowHeight-154.0f); glVertex2f(right,windowHeight-154.0f);
        glVertex2f(right,windowHeight-144.0f); glVertex2f(30,windowHeight-144.0f); glEnd();
    }
    if(puzzleView==PuzzleView::Escape) PuzzleRenderer::drawEscapePanel(escapePuzzle,trap,windowWidth,windowHeight);
    else if(puzzleView!=PuzzleView::None) PuzzleRenderer::drawPanel(entrancePuzzle,puzzleView==PuzzleView::Clue,windowWidth,windowHeight);
    if (scenes.opacity()>0) panel(0,0,float(windowWidth),float(windowHeight),scenes.opacity());
    glPopMatrix(); glMatrixMode(GL_PROJECTION); glPopMatrix();
    glMatrixMode(GL_MODELVIEW); glPopAttrib();
}

bool isWireframe = false; // Toggled by [SPACEBAR]: switches between solid filled and wireframe rendering
bool isTorchOn = true;    // [L] toggles the interior's warm overhead and sconce lighting.

void startNewGame(bool flooded) {
    trap.reset();entrancePuzzle=EntrancePuzzle();escapePuzzle.reset();
    podiumRevealed=false;puzzleView=PuzzleView::None;
    waterTime=0;floodShake.reset();
    relic.resetAnimation();props.resetParticles();
    templeRoom.setPortcullisY(trap.doorY());
    scenes.restart();camera.setPosition(0,2,16);camera.setYaw(0);
    isWireframe=false;isTorchOn=true;
    respawnNotice=flooded?5.0f:0;
}

// ==============================================================================================
// Function: loadTexture
// ==============================================================================================
GLuint loadTexture(const char* filename) {
#ifdef __EMSCRIPTEN__
    return webLoadTexture(filename);
#else
    GLuint tex = SOIL_load_OGL_texture(
        filename,
        SOIL_LOAD_AUTO,
        SOIL_CREATE_NEW_ID,
        SOIL_FLAG_MIPMAPS | SOIL_FLAG_INVERT_Y | SOIL_FLAG_TEXTURE_REPEATS
    );

    // Fallback error check: If the file is missing, warn the user in the console
    if (!tex) {
        printf("Notice: '%s' not found. Falling back to default material.\n", filename);
    }
    else {
        // Configure texture wrapping modes on both axes to repeat seamlessly
        glBindTexture(GL_TEXTURE_2D, tex);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);
    }
    return tex;
#endif
}

// ==============================================================================================
// Function: loadAllTextures
// ==============================================================================================
void loadAllTextures() {
    TempleTextures tex;
    tex.floor = loadTexture("floor.jpg");     // Stone floor pavers
    tex.wall = loadTexture("wall.jpg");       // Weathered carved stone wall blocks
    tex.pillar = loadTexture("pillar.jpg");   // Fluted classical marble pillar texture
    tex.dais = loadTexture("dais.jpg");       // Ornate altar dais stone
    tex.door = loadTexture("door.jpg");       // Heavy security portcullis slab
    tex.relic = loadTexture("relic.jpg");     // Center relic
    tex.gold = loadTexture("gold.jpg");       // Carved antique gold texture for mask
    templeRoom.setTextures(tex);
    props.setTextures(tex);
}

// ==============================================================================================
// Function: init
// ==============================================================================================
void init() {
    glClearColor(0.04f, 0.04f, 0.06f, 1.0f); // Dark moody atmospheric background color
    glEnable(GL_DEPTH_TEST);                  // Enable 3D depth buffer
    glEnable(GL_LIGHTING);                    // Enable OpenGL lighting calculations
    glEnable(GL_LIGHT0);                      // Turn on light source 0 (overhead torchlight)
    glEnable(GL_LIGHT1);                      // Turn on light source 1 (relic & mask illumination)
    glShadeModel(GL_SMOOTH);                  // Smooth lighting interpolation across polygons

    // Initialize subsystems and load resources
    loadAllTextures();
    templeRoom.init();
    relic.init();
    props.init();
    jungle.init();
    atmosphere.init();
    templeAtmosphere.init();
    templeVegetation.init();
    lastUpdateTime = glutGet(GLUT_ELAPSED_TIME);

    // Register props (fallen column, rubble, rune pedestal) with TempleRoom collision system
    templeRoom.addObstacles(props.getObstacles());
}

// ==============================================================================================
// Function: drawTempleEnvironment
// Renders all static architecture, animated relics, and decorative props.
// ==============================================================================================
void drawTempleEnvironment() {
    templeRoom.draw(renderer, isWireframe);
    WaterRenderer::drawSources(isWireframe);
    templeVegetation.draw(isWireframe);
    relic.draw(renderer, isWireframe, templeRoom.getTextures().relic, templeRoom.getTextures().gold, trap.collected());
    props.drawAll(renderer, isWireframe, waterTime);
    PuzzleRenderer::drawEscapeWorld(escapePuzzle,podiumRevealed,isWireframe);
}

// ==============================================================================================
// Function: display (GLUT Display Callback)
// ==============================================================================================
void display() {
    bool outside = scenes.scene() == Scene::Exterior;
    if(outside) atmosphere.clearColor();
    else glClearColor(0.04f,0.04f,0.06f,1);
    // Clear both the color buffer (wiping previous frame) and depth buffer (resetting distance checks)
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

    // Switch to the Modelview matrix (handles camera view and object world placement)
    glMatrixMode(GL_MODELVIEW);
    glLoadIdentity(); // Reset matrix to identity (origin)

    // 1. Position and orient the camera view
    if(!outside) {
        auto shake=floodShake.offset();
        glRotatef(shake.roll,0,0,1);glRotatef(shake.pitch,1,0,0);glRotatef(shake.yaw,0,1,0);
    }
    camera.apply();

    // 2. Update dynamic flickering ceiling light and relic mask illumination light
    if (outside) {
        // Restore every exterior light/fog/material setting before rendering another scene.
        glPushAttrib(GL_ALL_ATTRIB_BITS);
        atmosphere.lighting(isWireframe);
        jungle.draw(renderer,templeRoom.getTextures(),isWireframe,scenes.doorOpening());
        PuzzleRenderer::drawWorld(entrancePuzzle,templeRoom.getTextures(),isWireframe);
        atmosphere.draw(camera.getX(),camera.getY(),camera.getZ(),camera.getYaw(),isWireframe);
        glPopAttrib();
    } else {
        glPushAttrib(GL_ALL_ATTRIB_BITS);
        if(!trap.collected()) relic.updateLight();
        templeAtmosphere.lighting(waterTime,isTorchOn,!trap.collected(),isWireframe);
        drawTempleEnvironment();
        templeAtmosphere.drawMist(camera.getX(),camera.getY(),camera.getZ(),camera.getYaw(),waterTime,trap.waterHeight(),isWireframe);
        WaterRenderer::draw(trap,waterTime,isWireframe);
        glPopAttrib();
    }
    drawOverlay();

    // Swap back buffer to front buffer for clean, tear-free presentation
    glutSwapBuffers();
}

// ==============================================================================================
// Function: update (GLUT Timer Callback)
// ==============================================================================================
void update(int value) {
    int now = glutGet(GLUT_ELAPSED_TIME);
    float dt = (std::min)(0.1f, (std::max)(0.0f, (now-lastUpdateTime)/1000.0f));
    lastUpdateTime = now;
    respawnNotice=(std::max)(0.0f,respawnNotice-dt);
    entrancePuzzle.update(dt);
    if(scenes.scene()==Scene::Exterior) atmosphere.update(dt);
    // Drainage continues after the player leaves, preserving a consistent room on return.
    trap.update(dt);
    if(trap.fatal()) startNewGame(true);
    floodShake.update(dt,scenes.scene()==Scene::Interior && trap.phase()==TempleTrap::Phase::Flooding,trap.fillFraction());
    templeRoom.setPortcullisY(trap.doorY());
    if (scenes.update(dt)) {
        if(scenes.scene()==Scene::Interior) { camera.setPosition(0,2,9.4f); camera.setYaw(0); }
        else { camera.setPosition(0,2,-5.2f); camera.setYaw(180); }
    }
    if(scenes.scene()==Scene::Interior) {
        waterTime+=dt;
        if(!trap.collected()) relic.update(dt / 0.016f, dt);
        props.update(dt);
    }
    glutPostRedisplay();           // Request GLUT to call display() to render the updated frame
    glutTimerFunc(16, update, 0);  // Schedule next update tick in 16 milliseconds
}

// ==============================================================================================
// Function: reshape (GLUT Window Resize Callback)
// ==============================================================================================
void reshape(int w, int h) {
    windowWidth = (std::max)(1,w); windowHeight = (std::max)(1,h);
    if (h == 0) h = 1; // Prevent division by zero
    glViewport(0, 0, w, h); // Map the 3D rendering area to the entire window area

    // Switch to Projection matrix to configure the 3D camera lens
    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();
    gluPerspective(60.0, (float)w / (float)h, 0.1, 100.0);

    // Switch back to Modelview matrix for standard object transformations
    glMatrixMode(GL_MODELVIEW);
}

// ==============================================================================================
// Function: keyboard (Standard ASCII Keyboard Input Callback)
// ==============================================================================================
void keyboard(unsigned char key, int x, int y) {
    if(puzzleView!=PuzzleView::None) {
        if(key==27 || key==8) puzzleView=PuzzleView::None;
        else if(puzzleView==PuzzleView::Lock) {
            if(key>='1' && key<='3') entrancePuzzle.select(key-'1');
            if(key==' ') entrancePuzzle.rotate();
            if(key==13) entrancePuzzle.submit();
        } else if(puzzleView==PuzzleView::Escape) {
            if(key>='1' && key<='9') escapePuzzle.select(key-'1');
            if(key==' ') escapePuzzle.rotate();
            if(key=='q' || key=='Q') escapePuzzle.rotate(-1);
            if(key==13 && escapePuzzle.submit(trap.canRelease())) trap.release();
        }
        glutPostRedisplay();
        return;
    }
    if (key == 27) {
#ifndef __EMSCRIPTEN__
        exit(0);
#endif
        return;
    }
    if (scenes.busy()) return;
    if((key=='r' || key=='R') && scenes.scene()==Scene::Interior && trap.collected()) {
        startNewGame(false);
        glutPostRedisplay(); return;
    }
    if(key=='e' || key=='E') {
        if(nearMask()) trap.collect();
        else if(nearEscapePodium()) {
            if(!podiumRevealed) podiumRevealed=true;
            else puzzleView=PuzzleView::Escape;
        }
        else if(nearClue()) puzzleView=PuzzleView::Clue;
        else if(nearLock()) puzzleView=PuzzleView::Lock;
        else if(nearDoor()) scenes.travel(entrancePuzzle.solved(),!trap.exitLocked());
        glutPostRedisplay();
        return;
    }
    // First, check if the key is a camera drone movement command (W, A, S, D)
    float previousGround=JungleTerrain::height(camera.getX(),camera.getZ());
    if (camera.handleMovement(key, [](float px, float pz, float radius) {
        return scenes.scene()==Scene::Exterior ? jungle.isPositionValid(px,pz,radius) : templeRoom.isPositionValid(px,pz,radius);
    })) {
        if(scenes.scene()==Scene::Exterior) {
            float ground=JungleTerrain::height(camera.getX(),camera.getZ());
            camera.setPosition(camera.getX(),camera.getY()+ground-previousGround,camera.getZ());
        }
        glutPostRedisplay(); // Redraw immediately to show new camera position
        return;
    }

    // Process interactive toggle keys
    switch (key) {
    case 'm': case 'M':
        if(scenes.scene()==Scene::Exterior) atmosphere.toggleMist();
        else templeAtmosphere.toggleMist();
        break;
    case ' ': // Spacebar: toggle between wireframe mode and solid textured mode
        isWireframe = !isWireframe;
        break;
    case 'l': case 'L': // Toggle warm interior lighting; retain navigation fill and relic light.
        isTorchOn = !isTorchOn;
        break;
    case 27: // ASCII 27 is the Escape key: quit application
        exit(0);
        break;
    }
    glutPostRedisplay();
}

// ==============================================================================================
// Function: specialKeys (GLUT Special Key Callback)
// ==============================================================================================
void specialKeys(int key, int x, int y) {
    if(puzzleView!=PuzzleView::None) {
        if(puzzleView==PuzzleView::Lock) {
            if(key==GLUT_KEY_LEFT) entrancePuzzle.moveSelection(-1);
            if(key==GLUT_KEY_RIGHT) entrancePuzzle.moveSelection(1);
            if(key==GLUT_KEY_UP) entrancePuzzle.rotate(1);
            if(key==GLUT_KEY_DOWN) entrancePuzzle.rotate(-1);
        } else if(puzzleView==PuzzleView::Escape) {
            if(key==GLUT_KEY_LEFT) escapePuzzle.move(-1,0);
            if(key==GLUT_KEY_RIGHT) escapePuzzle.move(1,0);
            if(key==GLUT_KEY_UP) escapePuzzle.move(0,-1);
            if(key==GLUT_KEY_DOWN) escapePuzzle.move(0,1);
        }
        glutPostRedisplay();
        return;
    }
    if (scenes.busy()) return;
    float ground=scenes.scene()==Scene::Exterior?JungleTerrain::height(camera.getX(),camera.getZ()):0;
    if (camera.handleSpecial(key, TempleRoom::WALL_HEIGHT+ground)) {
        if(scenes.scene()==Scene::Exterior && camera.getY()<ground+0.8f)
            camera.setPosition(camera.getX(),ground+0.8f,camera.getZ());
        glutPostRedisplay();
    }
}

// ==============================================================================================
// Function: main
// ==============================================================================================
int main(int argc, char** argv) {
    // Initialize the GLUT toolkit
    glutInit(&argc, argv);

    // Configure display mode: Double buffering, RGB color buffer, and Depth buffer
    glutInitDisplayMode(GLUT_DOUBLE | GLUT_RGB | GLUT_DEPTH);

    // Set initial window size (950x700 pixels) and title
    glutInitWindowSize(950, 700);
    glutCreateWindow("The Dimensional Containment Breach");

    // Run our custom scene initialization
    init();

    // Register GLUT event callback functions
    glutDisplayFunc(display);       // Called whenever the window needs rendering
    glutReshapeFunc(reshape);       // Called when window is resized
    glutKeyboardFunc(keyboard);     // Called when a standard key is pressed
    glutSpecialFunc(specialKeys);   // Called when a special key (arrow keys) is pressed
    glutTimerFunc(0, update, 0);    // Start the recurring 60 FPS animation timer loop

    glutMainLoop();
    return 0;
}
