#include <Geode/Geode.hpp>
#include <Geode/modify/EditorUI.hpp>
#include <cmath>
#include <cstdlib>
#include <set>
#include <string>
#include <utility>
#include <vector>

using namespace geode::prelude;

struct Theme {
    char const* name;
    ccColor3B line, block, glow, bg, ground;
};

static Theme const THEMES[4] = {
    { "Neon",  { 255, 90, 255 },  { 45, 8, 85 },  { 200, 40, 255 }, { 55, 10, 100 }, { 35, 5, 70 } },
    { "Aqua",  { 90, 255, 220 },  { 8, 55, 65 },  { 30, 220, 200 }, { 10, 70, 80 },  { 6, 45, 55 } },
    { "Polar", { 220, 235, 255 }, { 20, 28, 55 }, { 110, 150, 255 }, { 12, 16, 40 }, { 16, 22, 50 } },
    { "Candy", { 255, 220, 240 }, { 120, 40, 85 }, { 255, 110, 190 }, { 140, 60, 110 }, { 100, 35, 75 } },
};

class $modify(DecoEditorUI, EditorUI) {
    struct Fields {
        CCMenu* panel = nullptr;
        CCLabelBMFont* title = nullptr;
        int theme = 0;
    };

    void addButton(CCMenu* menu, char const* text, SEL_MenuHandler handler, float x, float y) {
        auto button = CCMenuItemSpriteExtra::create(ButtonSprite::create(text), this, handler);
        button->setScale(0.55f);
        button->m_baseScale = 0.55f;
        button->setPosition({ x, y });
        menu->addChild(button);
    }

    bool init(LevelEditorLayer* layer) {
        if (!EditorUI::init(layer)) return false;

        auto size = CCDirector::get()->getWinSize();

        auto panel = CCMenu::create();
        panel->setPosition({ 110.f, size.height - 110.f });
        m_fields->panel = panel;

        auto bg = CCScale9Sprite::create("GJ_square01.png");
        bg->setContentSize({ 170.f, 90.f });
        panel->addChild(bg, -1);

        auto title = CCLabelBMFont::create("Neon", "goldFont.fnt");
        title->setScale(0.6f);
        title->setPosition({ 0.f, 22.f });
        panel->addChild(title);
        m_fields->title = title;

        addButton(panel, "<", menu_selector(DecoEditorUI::onPrev), -60.f, 22.f);
        addButton(panel, ">", menu_selector(DecoEditorUI::onNext), 60.f, 22.f);
        addButton(panel, "Decorate", menu_selector(DecoEditorUI::onDecorate), -18.f, -18.f);
        addButton(panel, "X", menu_selector(DecoEditorUI::onToggle), 62.f, -18.f);
        this->addChild(panel, 100);

        auto toggle = CCMenu::create();
        toggle->setPosition({ 0.f, 0.f });
        addButton(toggle, "Menu", menu_selector(DecoEditorUI::onToggle), 90.f, 105.f);
        this->addChild(toggle, 100);
        return true;
    }

    void onToggle(CCObject*) {
        m_fields->panel->setVisible(!m_fields->panel->isVisible());
    }

    void changeTheme(int step) {
        m_fields->theme = (m_fields->theme + step + 4) % 4;
        m_fields->title->setString(THEMES[m_fields->theme].name);
    }

    void onPrev(CCObject*) { changeTheme(-1); }
    void onNext(CCObject*) { changeTheme(1); }

    void setChannel(int id, ccColor3B color, bool blending) {
        auto action = m_editorLayer->m_effectManager->getColorAction(id);
        if (!action) return;
        action->m_fromColor = color;
        action->m_color = color;
        action->m_blending = blending;
    }

    void paint(GameObject* obj, int channel) {
        if (!obj) return;
        if (obj->m_baseColor) obj->m_baseColor->m_colorID = channel;
        if (obj->m_detailColor) obj->m_detailColor->m_colorID = channel;
    }

    GameObject* place(int id, float x, float y, int channel, float rotation, float scale) {
        auto obj = m_editorLayer->createObject(id, { x, y }, false);
        if (!obj) return nullptr;
        obj->setRotation(rotation);
        if (scale != 1.f) {
            obj->updateCustomScaleX(scale);
            obj->updateCustomScaleY(scale);
        }
        paint(obj, channel);
        return obj;
    }

    void onDecorate(CCObject*) {
        CCArray* source = this->getSelectedObjects();
        if (!source || source->count() == 0) source = m_editorLayer->m_objects;

        std::vector<GameObject*> blocks;
        for (auto obj : CCArrayExt<GameObject*>(source)) {
            if (obj->m_objectType == GameObjectType::Solid) blocks.push_back(obj);
        }
        if (blocks.empty()) {
            FLAlertLayer::create("Auto Deco", "No solid blocks found.", "OK")->show();
            return;
        }

        std::set<std::pair<int, int>> cells;
        for (auto obj : CCArrayExt<GameObject*>(m_editorLayer->m_objects)) {
            if (obj->m_objectType != GameObjectType::Solid) continue;
            cells.insert({
                static_cast<int>(std::floor(obj->getPositionX() / 30.f)),
                static_cast<int>(std::floor(obj->getPositionY() / 30.f))
            });
        }

        auto const& theme = THEMES[m_fields->theme];
        setChannel(900, theme.line, false);
        setChannel(901, theme.block, false);
        setChannel(902, theme.glow, true);
        setChannel(1000, theme.bg, false);
        setChannel(1001, theme.ground, false);

        int const dx[4] = { 0, 1, 0, -1 };
        int const dy[4] = { 1, 0, -1, 0 };

        for (auto block : blocks) {
            paint(block, 901);
            float px = block->getPositionX();
            float py = block->getPositionY();
            int cx = static_cast<int>(std::floor(px / 30.f));
            int cy = static_cast<int>(std::floor(py / 30.f));

            for (int side = 0; side < 4; side++) {
                if (cells.count({ cx + dx[side], cy + dy[side] })) continue;
                // thin line on the edge, soft gradient outside it
                place(468, px + dx[side] * 14.f, py + dy[side] * 14.f, 900, 90.f * side, 1.f);
                place(1011, px + dx[side] * 30.f, py + dy[side] * 30.f, 902, 90.f * side, 1.f);
            }

            // random dots and glow orbs in the air above
            if (std::rand() % 4 == 0) {
                float x = px + static_cast<float>(std::rand() % 61 - 30);
                float y = py + static_cast<float>(60 + std::rand() % 151);
                int id = std::rand() % 5 == 0 ? 1887 : 1764;
                float scale = 0.4f + static_cast<float>(std::rand() % 60) / 100.f;
                place(id, x, y, 902, 0.f, scale);
            }
        }
    }
};
