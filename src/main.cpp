#include <Geode/Geode.hpp>
#include <Geode/modify/EditorUI.hpp>
#include <cmath>
#include <cstdlib>
#include <cstdlib>
#include <vector>

using namespace geode::prelude;

class $modify(DecoEditorUI, EditorUI) {
    bool init(LevelEditorLayer* layer) {
        if (!EditorUI::init(layer)) return false;

        auto menu = CCMenu::create();
        menu->setID("menu"_spr);
        auto button = CCMenuItemSpriteExtra::create(
            ButtonSprite::create("Deco"), this,
            menu_selector(DecoEditorUI::onAutoDeco)
        );
        button->setScale(0.6f);
        menu->addChild(button);

        auto space = CCMenuItemSpriteExtra::create(
            ButtonSprite::create("Space"), this,
            menu_selector(DecoEditorUI::onSpace)
        );
        space->setScale(0.6f);
        space->setPositionX(75.f);
        menu->addChild(space);

        auto space = CCMenuItemSpriteExtra::create(
            ButtonSprite::create("Space"), this,
            menu_selector(DecoEditorUI::onSpace)
        );
        space->setScale(0.6f);
        space->setPosition({ 0.f, -30.f });
        menu->addChild(space);

        auto size = CCDirector::get()->getWinSize();
        menu->setPosition({ 90.f, size.height - 60.f });
        this->addChild(menu, 100);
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

    // Scatters the chosen object (star, dot, planet) as a sky above the selection
    void onSpace(CCObject*) {
        int decoID = m_selectedObjectIndex;
        auto selected = this->getSelectedObjects();

        if (decoID <= 0 || !selected || selected->count() == 0) {
            FLAlertLayer::create("Space", "Pick a star object in the Build tab and select some blocks.", "OK")->show();
            return;
        }

        std::vector<CCPoint> blocks;
        for (auto obj : CCArrayExt<GameObject*>(selected)) {
            blocks.push_back(obj->getPosition());
        }

        for (auto const& pos : blocks) {
            // about one star per three blocks
            if (std::rand() % 3 != 0) continue;
            float x = pos.x + static_cast<float>(std::rand() % 61 - 30);
            float y = pos.y + static_cast<float>(60 + std::rand() % 151);
            m_editorLayer->createObject(decoID, { x, y }, false);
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
