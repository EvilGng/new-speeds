#include <Geode/Geode.hpp>
#include <Geode/modify/EditorUI.hpp>
#include <Geode/modify/GJBaseGameLayer.hpp>
#include <Geode/modify/PlayerObject.hpp>
#include <Geode/modify/PlayLayer.hpp>
#include <Geode/modify/LevelEditorLayer.hpp>
#include <cmath>

using namespace geode::prelude;

// Custom speeds are saved in the level using these group IDs
struct Custom { int group; float value; char const* name; };
static constexpr Custom CUSTOM[] = {
    { 9001, 0.45f, "0.25x" },
    { 9002, 1.95f, "5x" },
    { 9003, 2.30f, "6x" },
};

static float s_base = 0.f;   // normal speed of the portal
static float s_custom = 0.f; // speed to apply instead

static float baseSpeed(int id) {
    switch (id) {
        case 200: return 0.7f;
        case 201: return 0.9f;
        case 202: return 1.1f;
        case 203: return 1.3f;
        case 1334: return 1.6f;
        default: return 0.f;
    }
}

static int customIndex(GameObject* obj) {
    if (!obj->m_groups) return -1;
    for (int i = 0; i < obj->m_groupCount; i++)
        for (int c = 0; c < 3; c++)
            if (obj->m_groups->at(i) == CUSTOM[c].group) return c;
    return -1;
}

class $modify(GJBaseGameLayer) {
    bool canBeActivatedByPlayer(PlayerObject* player, EffectGameObject* object) {
        bool ok = GJBaseGameLayer::canBeActivatedByPlayer(player, object);
        float base = baseSpeed(object->m_objectID);
        if (ok && base > 0.f) {
            int c = customIndex(object);
            s_base = base;
            s_custom = c < 0 ? 0.f : CUSTOM[c].value;
        }
        return ok;
    }
};

class $modify(PlayerObject) {
    void updateTimeMod(float speed, bool noEffects) {
        if (s_custom > 0.f && std::fabs(speed - s_base) < 0.01f) speed = s_custom;
        PlayerObject::updateTimeMod(speed, noEffects);
    }
};

class $modify(PlayLayer) {
    void resetLevel() {
        s_custom = 0.f;
        PlayLayer::resetLevel();
    }
};

class $modify(LevelEditorLayer) {
    void onPlaytest() {
        s_custom = 0.f;
        LevelEditorLayer::onPlaytest();
    }
};

class $modify(SpeedEditorUI, EditorUI) {
    bool init(LevelEditorLayer* layer) {
        if (!EditorUI::init(layer)) return false;

        auto menu = CCMenu::create();
        auto button = CCMenuItemSpriteExtra::create(
            ButtonSprite::cre
