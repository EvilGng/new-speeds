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

// Custom portals get their own color: 0.25x white, 5x cyan, 6x black-purple
static void paint(GameObject* obj) {
    if (baseSpeed(obj->m_objectID) <= 0.f) return;
    int c = customIndex(obj);
    if (c < 0) return;
    static ccColor3B const colors[] = { {255, 255, 255}, {0, 255, 255}, {110, 0, 170} };
    obj->setColor(colors[c]);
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
    struct Fields { std::vector<GameObject*> portals; };

    void addObject(GameObject* obj) {
        PlayLayer::addObject(obj);
        if (obj && baseSpeed(obj->m_objectID) > 0.f && customIndex(obj) >= 0)
            m_fields->portals.push_back(obj);
    }

    void postUpdate(float dt) {
        PlayLayer::postUpdate(dt);
        for (auto obj : m_fields->portals) paint(obj);
    }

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
            ButtonSprite::create("Speed"), this,
            menu_selector(SpeedEditorUI::onCycleSpeed)
        );
        menu->addChild(button);
        auto size = CCDirector::get()->getWinSize();
        menu->setPosition({ size.width - 35.f, size.height / 2 + 40.f });
        this->addChild(menu, 100);
        this->schedule(schedule_selector(SpeedEditorUI::repaint), 0.2f);
        return true;
    }

    void repaint(float) {
        for (auto obj : CCArrayExt<GameObject*>(m_editorLayer->m_objects))
            if (!obj->m_isSelected) paint(obj);
    }

    void onCycleSpeed(CCObject*) {
        auto selected = CCArray::create();
        if (m_selectedObject) selected->addObject(m_selectedObject);
        else if (auto many = this->getSelectedObjects()) selected->addObjectsFromArray(many);

        std::string result = "Select a speed portal first";
        for (auto obj : CCArrayExt<GameObject*>(selected)) {
            if (baseSpeed(obj->m_objectID) <= 0.f) continue;
            int old = customIndex(obj);
            if (old >= 0) m_editorLayer->removeFromGroup(obj, CUSTOM[old].group);
            int next = old + 1;
            if (next < 3) {
                m_editorLayer->addToGroup(obj, CUSTOM[next].group, false);
                result = std::string("Portal speed: ") + CUSTOM[next].name;
            } else {
                obj->setColor({255, 255, 255});
                result = "Portal back to normal";
            }
        }
        Notification::create(result)->show();
    }
};
