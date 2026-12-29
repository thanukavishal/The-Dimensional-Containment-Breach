#pragma once
#include <algorithm>

enum class Scene { Exterior, Interior };

// Progress belongs to the game, not to a rendered scene. Switching never reinitializes either scene.
class SceneManager {
public:
    Scene scene() const { return current; }
    bool busy() const { return phase != Phase::Idle; }
    float opacity() const { return fade; }
    float doorOpening() const { return door; }
    void restart() {
        current=Scene::Exterior;phase=Phase::FadeIn;fade=1;door=0;
    }

    bool travel(bool entranceUnlocked = false, bool exitAllowed = true) {
        if (busy()) return false;
        if (current == Scene::Exterior && !entranceUnlocked) return false;
        if (current == Scene::Interior && !exitAllowed) return false;
        phase = current == Scene::Exterior && door < 1.0f ? Phase::Opening : Phase::FadeOut;
        return true;
    }

    // Returns true exactly once, at full black, when the destination camera must be placed.
    bool update(float dt) {
        dt = (std::max)(0.0f, (std::min)(dt, 0.1f));
        switch (phase) {
        case Phase::Opening:
            door = (std::min)(1.0f, door + dt / 1.1f);
            if (door >= 1.0f) phase = Phase::FadeOut;
            break;
        case Phase::FadeOut:
            fade = (std::min)(1.0f, fade + dt / 0.65f);
            if (fade >= 1.0f) {
                current = current == Scene::Exterior ? Scene::Interior : Scene::Exterior;
                phase = Phase::FadeIn;
                return true;
            }
            break;
        case Phase::FadeIn:
            fade = (std::max)(0.0f, fade - dt / 0.65f);
            if (fade <= 0.0f) phase = Phase::Idle;
            break;
        default: break;
        }
        return false;
    }

private:
    enum class Phase { Idle, Opening, FadeOut, FadeIn };
    Scene current = Scene::Exterior;
    Phase phase = Phase::Idle;
    float fade = 0.0f;
    float door = 0.0f;
};
