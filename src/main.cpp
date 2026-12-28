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

// Custom portals get their own color: 0.25x dim, 5x blue, 6x dark red
static void paint(GameObject* obj) {
    if (baseSpeed(obj->m_objectID) <= 0.f) return;
    int c = customIndex(obj);
    if (c < 0) return;
    static ccColor3B const colors[] = { {120, 120, 120}, {110, 110, 255}, {130, 40, 40} };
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

static int s_pick = 0; // 0 = normal object, 1..3 = custom portal chosen in the build bar

// which vanilla portal each custom portal is built on
static constexpr int BASE_ID[] = { 200, 203, 1334 };

class $modify(SpeedEditorUI, EditorUI) {
    bool init(LevelEditorLayer* layer) {
        s_pick = 0;
        if (!EditorUI::init(layer)) return false;

        for (auto bar : CCArrayExt<EditButtonBar*>(m_createButtonBars)) {
            bool speedBar = false;
            for (auto node : CCArrayExt<CCNode*>(bar->m_buttonArray)) {
                auto item = typeinfo_cast<CreateMenuItem*>(node);
                if (item && item->m_objectID == 200) speedBar = true;
            }
            if (!speedBar) continue;

            for (int c = 0; c < 3; c++) {
                auto item = this->getCreateBtn(BASE_ID[c], 4);
                item->setUserObject("pick"_spr, CCInteger::create(c + 1));
                auto label = CCLabelBMFont::create(CUSTOM[c].name, "bigFont.fnt");
                label->setScale(0.35f);
                label->setPosition({ item->getContentSize().width / 2, 8.f });
                item->addChild(label, 10);
                bar->m_buttonArray->addObject(item);
                m_createButtonArray->addObject(item);
            }
            auto gm = GameManager::get();
            bar->loadFromItems(bar->m_buttonArray,
                gm->getIntGameVariable("0049"), gm->getIntGameVariable("0050"), true);
            break;
        }

        this->schedule(schedule_selector(SpeedEditorUI::repaint), 0.2f);
        return true;
    }

    void onCreateButton(CCObject* sender) {
        auto node = typeinfo_cast<CCNode*>(sender);
        auto pick = node ? typeinfo_cast<CCInteger*>(node->getUserObject("pick"_spr)) : nullptr;
        s_pick = pick ? pick->getValue() : 0;
        EditorUI::onCreateButton(sender);
    }

    GameObject* createObject(int objectID, CCPoint position) {
        auto obj = EditorUI::createObject(objectID, position);
        if (obj && s_pick > 0 && objectID == BASE_ID[s_pick - 1]) {
            m_editorLayer->addToGroup(obj, CUSTOM[s_pick - 1].group, false);
            paint(obj);
        }
        return obj;
    }

    void repaint(float) {
        for (auto obj : CCArrayExt<GameObject*>(m_editorLayer->m_objects))
            if (!obj->m_isSelected) paint(obj);
    }
};
