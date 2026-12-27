#include <Geode/Geode.hpp>
#include <Geode/modify/EditorUI.hpp>
#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <vector>

using namespace geode::prelude;

// draggable window: hold the title bar to move it
class DecoPanel : public CCLayer {
    CCPoint m_offset;

public:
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
        this->setContentSize({ 160.f, 80.f });

        auto bg = CCScale9Sprite::create("GJ_square01.png");
        bg->setContentSize({ 160.f, 80.f });
        bg->setPosition({ 80.f, 40.f });
        this->addChild(bg);

        auto title = CCLabelBMFont::create("Auto Deco", "goldFont.fnt");
        title->setScale(0.55f);
        title->setPosition({ 80.f, 65.f });
        this->addChild(title);

        this->setTouchMode(kCCTouchesOneByOne);
        this->setTouchPriority(-500);
        this->setTouchEnabled(true);
        return true;
    }

    bool ccTouchBegan(CCTouch* touch, CCEvent*) override {
        auto local = this->convertToNodeSpace(touch->getLocation());
        bool onTitle = local.x >= 0.f && local.x <= 160.f && local.y >= 50.f && local.y <= 80.f;
        if (!onTitle || !this->isVisible()) return false;
        m_offset = this->getPosition() - this->getParent()->convertToNodeSpace(touch->getLocation());
        return true;
    }

    void ccTouchMoved(CCTouch* touch, CCEvent*) override {
        auto size = CCDirector::get()->getWinSize();
        auto pos = this->getParent()->convertToNodeSpace(touch->getLocation()) + m_offset;
        pos.x = std::clamp(pos.x, 80.f, size.width - 80.f);
        pos.y = std::clamp(pos.y, 40.f, size.height - 40.f);
        this->setPosition(pos);
    }

    void ccTouchEnded(CCTouch*, CCEvent*) override {
        Mod::get()->setSavedValue<float>("panel-x", this->getPositionX());
        Mod::get()->setSavedValue<float>("panel-y", this->getPositionY());
    }
};

class $modify(DecoEditorUI, EditorUI) {
    bool init(LevelEditorLayer* layer) {
        if (!EditorUI::init(layer)) return false;

        auto panel = DecoPanel::create();
        panel->setID("panel"_spr);

        auto menu = CCMenu::create();
        menu->setPosition({ 80.f, 28.f });

        auto deco = CCMenuItemSpriteExtra::create(
            ButtonSprite::create("Deco"), this,
            menu_selector(DecoEditorUI::onAutoDeco)
        );
        deco->setScale(0.6f);
        deco->m_baseScale = 0.6f;
        deco->setPositionX(-36.f);
        menu->addChild(deco);

        auto space = CCMenuItemSpriteExtra::create(
            ButtonSprite::create("Space"), this,
            menu_selector(DecoEditorUI::onSpace)
        );
        space->setScale(0.6f);
        space->m_baseScale = 0.6f;
        space->setPositionX(36.f);
        menu->addChild(space);
        panel->addChild(menu);

        auto size = CCDirector::get()->getWinSize();
        panel->setPosition({
            Mod::get()->getSavedValue<float>("panel-x", 110.f),
            Mod::get()->getSavedValue<float>("panel-y", size.height - 80.f)
        });
        this->addChild(panel, 100);
        return true;
    }

    void onAutoDeco(CCObject*) {
        int decoID = m_selectedObjectIndex;
        auto selected = this->getSelectedObjects();

        if (decoID <= 0) {
            FLAlertLayer::create("Auto Deco", "Pick a deco object in the Build tab first.", "OK")->show();
            return;
        }
        if (!selected || selected->count() == 0) {
            FLAlertLayer::create("Auto Deco", "Select some blocks first.", "OK")->show();
            return;
        }

        std::vector<CCPoint> blocks;
        for (auto obj : CCArrayExt<GameObject*>(selected)) {
            blocks.push_back(obj->getPosition());
        }

        // one grid cell is 30 units
        for (auto const& pos : blocks) {
            bool covered = false;
            for (auto const& other : blocks) {
                if (std::abs(other.x - pos.x) < 1.f && std::abs(other.y - pos.y - 30.f) < 1.f) {
                    covered = true;
                    break;
                }
            }
            if (!covered) {
                m_editorLayer->createObject(decoID, { pos.x, pos.y + 30.f }, false);
            }
        }
    }

    // scatters the chosen object as stars high above the selected blocks
    void onSpace(CCObject*) {
        int starID = m_selectedObjectIndex;
        auto selected = this->getSelectedObjects();

        if (starID <= 0 || !selected || selected->count() == 0) {
            FLAlertLayer::create("Space", "Pick a star or dot in the Build tab, then select blocks.", "OK")->show();
            return;
        }

        std::vector<CCPoint> blocks;
        for (auto obj : CCArrayExt<GameObject*>(selected)) {
            blocks.push_back(obj->getPosition());
        }

        for (auto const& pos : blocks) {
            if (std::rand() % 100 >= 40) continue;

            float x = pos.x + static_cast<float>(std::rand() % 31 - 15);
            float y = pos.y + static_cast<float>(90 + std::rand() % 151);
            auto star = m_editorLayer->createObject(starID, { x, y }, false);
            if (!star) continue;

            float scale = 0.3f + static_cast<float>(std::rand() % 50) / 100.f;
            star->updateCustomScaleX(scale);
            star->updateCustomScaleY(scale);
            star->setRotation(static_cast<float>(std::rand() % 360));
        }
    }
};
