#pragma once
#include "EntrancePuzzle.h"
#include "TempleRoom.h"
#include "EscapePuzzle.h"
#include "TempleTrap.h"

namespace PuzzleRenderer {
    // Unit-sized XY glyph, shared by the carved clue, world controls and HUD.
    void glyph(int symbol);
    void drawWorld(const EntrancePuzzle& puzzle, const TempleTextures& textures, bool wireframe);
    void drawPanel(const EntrancePuzzle& puzzle, bool clue, int width, int height);
    void drawEscapeWorld(const EscapePuzzle& puzzle,bool revealed,bool wireframe);
    void drawEscapePanel(const EscapePuzzle& puzzle,const TempleTrap& trap,int width,int height);
}
