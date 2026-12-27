#include <Geode/Geode.hpp>
#include <Geode/modify/EditorUI.hpp>
#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <string>
#include <vector>

using namespace geode::prelude;

class DecoPanel : public CCLayer {
    CCPoint m_offset;

public:
    CCLabelBMFont* m_title = nullptr;

    static DecoPanel* create() {
        auto ret = new DecoPanel();
        if (ret->init()) {
            ret->autorelease();
            return ret;
        }
        delete ret;
        return nullptr;
    }

    bool init() override {
        if (!CCLayer::init()) return false;
        this->ignoreAnchorPointForPosition(false);
        this->setAnchorPoint({ 0.5f, 0.5f });
        this->setContentSize({ 180.f, 120.f });

        auto bg = CCScale9Sprite::create("GJ_square01.png");
        bg->setContentSize({ 180.f, 120.f });
        bg->setPosition({ 90.f, 60.f });
        this->addChild(bg);

        m_title = CCLabelBMFont::create("Style 1", "goldFont.fnt");
        m_title->setScale(0.55f);
        m_title->setPosition({ 90.f, 104.f });
        this->addChild(m_title);

        this->setTouchMode(kCCTouchesOneByOne);
        this->setTouchPriority(-500);
        this->setTouchEnabled(true);
        return true;
    }

    bool ccTouchBegan(CCTouch* touch, CCEvent*) override {
        auto local = this->convertToNodeSpace(touch->getLocation());
        bool onTitle = local.x >= 0.f && local.x <= 180.f && local.y >= 90.f && local.y <= 120.f;
        if (!onTitle || !this->isVisible()) return false;
        m_offset = this->getPosition() - this->getParent()->convertToNodeSpace(touch->getLocation());
        return true;
    }

    void ccTouchMoved(CCTouch* touch, CCEvent*) override {
        auto size = CCDirector::get()->getWinSize();
        auto pos = this->getParent()->convertToNodeSpace(touch->getLocation()) + m_offset;
        pos.x = std::clamp(pos.x, 90.f, size.width - 90.f);
        pos.y = std::clamp(pos.y, 60.f, size.height - 60.f);
        this->setPosition(pos);
    }
};

class $modify(DecoEditorUI, EditorUI) {
    struct Fields {
        DecoPanel* panel = nullptr;
        int style = 1;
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

        auto panel = DecoPanel::create();
        panel->setID("panel"_spr);
        m_fields->panel = panel;

        auto menu = CCMenu::create();
        menu->setPosition({ 0.f, 0.f });
        addButton(menu, "Edge", menu_selector(DecoEditorUI::onEdge), 50.f, 76.f);
        addButton(menu, "Fill", menu_selector(DecoEditorUI::onFill), 130.f, 76.f);
        addButton(menu, "Style", menu_selector(DecoEditorUI::onStyle), 50.f, 46.f);
        addButton(menu, "Space", menu_selector(DecoEditorUI::onSpace), 130.f, 46.f);
        addButton(menu, "Decorate!", menu_selector(DecoEditorUI::onDecorate), 90.f, 17.f);
        panel->addChild(menu);

        auto size = CCDirector::get()->getWinSize();
        panel->setPosition({ 140.f, size.height - 100.f });
        this->addChild(panel, 100);
        return true;
    }

    std::string key(char const* part) {
        return std::string(part) + std::to_string(m_fields->style);
    }

    void info(char const* text) {
        FLAlertLayer::create("Auto Deco", text, "OK")->show();
    }

    void save(char const* part) {
        if (m_selectedObjectIndex <= 0) {
            info("Pick an object in the Build tab first.");
            return;
        }
        Mod::get()->setSavedValue<int>(key(part), m_selectedObjectIndex);
        info("Saved to this style.");
    }

    void onEdge(CCObject*) { save("edge"); }
    void onFill(CCObject*) { save("fill"); }

    void onStyle(CCObject*) {
        m_fields->style = m_fields->style % 3 + 1;
        auto text = "Style " + std::to_string(m_fields->style);
        m_fields->panel->m_title->setString(text.c_str());
    }

    std::vector<CCPoint> selectedPositions() {
        std::vector<CCPoint> result;
        auto selected = this->getSelectedObjects();
        if (!selected) return result;
        for (auto obj : CCArrayExt<GameObject*>(selected)) {
            result.push_back(obj->getPosition());
        }
        return result;
    }

    void onDecorate(CCObject*) {
        int edge = Mod::get()->getSavedValue<int>(key("edge"), 0);
        int fill = Mod::get()->getSavedValue<int>(key("fill"), 0);
        auto blocks = selectedPositions();

        if (blocks.empty() || (edge <= 0 && fill <= 0)) {
            info("Set Edge or Fill, then select blocks.");
            return;
        }

        auto has = [&](float x, float y) {
            for (auto const& b : blocks) {
                if (std::abs(b.x - x) < 1.f && std::abs(b.y - y) < 1.f) return true;
            }
            return false;
        };

        float const dx[4] = { 0.f, 30.f, 0.f, -30.f };
        float const dy[4] = { 30.f, 0.f, -30.f, 0.f };

        for (auto const& pos : blocks) {
            if (fill > 0) m_editorLayer->createObject(fill, pos, false);
            if (edge <= 0) continue;
            for (int side = 0; side < 4; side++) {
                float x = pos.x + dx[side];
                float y = pos.y + dy[side];
                if (has(x, y)) continue;
                auto obj = m_editorLayer->createObject(edge, { x, y }, false);
                if (obj) obj->setRotation(90.f * side);
            }
        }
    }

    void onSpace(CCObject*) {
        int star = m_selectedObjectIndex;
        auto blocks = selectedPositions();

        if (star <= 0 || blocks.empty()) {
            info("Pick a star in the Build tab, then select blocks.");
            return;
        }

        for (auto const& pos : blocks) {
            if (std::rand() % 100 >= 40) continue;
            float x = pos.x + static_cast<float>(std::rand() % 31 - 15);
            float y = pos.y + static_cast<float>(90 + std::rand() % 151);
            auto obj = m_editorLayer->createObject(star, { x, y }, false);
            if (!obj) continue;
            float scale = 0.3f + static_cast<float>(std::rand() % 50) / 100.f;
            obj->updateCustomScaleX(scale);
            obj->updateCustomScaleY(scale);
        }
    }
};
