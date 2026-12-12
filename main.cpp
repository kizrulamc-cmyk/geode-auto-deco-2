#include <Geode/Geode.hpp>
#include <Geode/ui/Popup.hpp>
#include <Geode/modify/CCKeyboardDispatcher.hpp>
#include "AutoBuildPopup.hpp"

using namespace geode::prelude;

// General menu (shown outside the editor)
class MenuPopup : public Popup<> {
protected:
    bool setup() override {
        this->setTitle("Mod Menu");
        auto size = m_mainLayer->getContentSize();

        auto menu = CCMenu::create();
        menu->setPosition({0, 0});
        m_mainLayer->addChild(menu);

        auto toggler = CCMenuItemToggler::createWithStandardSprites(
            this, menu_selector(MenuPopup::onToggle), 0.8f
        );
        toggler->toggle(Mod::get()->getSavedValue<bool>("example-option", false));
        toggler->setPosition({size.width / 2 - 70.f, size.height / 2});
        menu->addChild(toggler);

        auto label = CCLabelBMFont::create("Example option", "bigFont.fnt");
        label->setScale(0.5f);
        label->setAnchorPoint({0.f, 0.5f});
        label->setPosition({size.width / 2 - 45.f, size.height / 2});
        m_mainLayer->addChild(label);

        auto hint = CCLabelBMFont::create("Open the editor, then press\nRight Shift for Auto Build", "chatFont.fnt");
        hint->setScale(0.6f);
        hint->setPosition({size.width / 2, 35.f});
        m_mainLayer->addChild(hint);

        return true;
    }

    void onToggle(CCObject* sender) {
        auto on = !static_cast<CCMenuItemToggler*>(sender)->isToggled();
        Mod::get()->setSavedValue("example-option", on);
    }

public:
    static MenuPopup* create() {
        auto ret = new MenuPopup();
        if (ret->initAnchored(300.f, 200.f)) {
            ret->autorelease();
            return ret;
        }
        CC_SAFE_DELETE(ret);
        return nullptr;
    }
};

// Right Shift: Auto Build menu in the editor, general menu everywhere else
class $modify(MenuKeyDispatcher, CCKeyboardDispatcher) {
    bool dispatchKeyboardMSG(enumKeyCodes key, bool down, bool repeat) {
        if (down && !repeat && key == KEY_RightShift) {
            auto scene = CCDirector::get()->getRunningScene();
            if (scene) {
                if (scene->getChildByType<LevelEditorLayer>(0)) {
                    if (!scene->getChildByType<AutoBuildPopup>(0))
                        AutoBuildPopup::create()->show();
                } else if (!scene->getChildByType<MenuPopup>(0)) {
                    MenuPopup::create()->show();
                }
            }
        }
        return CCKeyboardDispatcher::dispatchKeyboardMSG(key, down, repeat);
    }
};
