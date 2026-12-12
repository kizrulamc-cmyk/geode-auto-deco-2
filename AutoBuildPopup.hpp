#pragma once
#include <Geode/Geode.hpp>
#include <Geode/ui/Popup.hpp>
#include <Geode/ui/Notification.hpp>
#include <array>
#include <cmath>
#include <random>
#include <algorithm>

using namespace geode::prelude;

namespace autobuild {

    // ---------- Settings ----------
    enum Param { Pattern, Length, Spacing, Height, Block, Hazard, Seed, ParamCount };

    struct ParamInfo { const char* name; const char* key; int min; int max; int step; int def; };

    inline constexpr ParamInfo INFO[ParamCount] = {
        {"Pattern",        "pattern", 0, 4,   1, 0},
        {"Length",         "length",  5, 200, 5, 30},
        {"Spacing / Step", "spacing", 1, 10,  1, 3},
        {"Height",         "height",  1, 8,   1, 3},
        {"Block type",     "block",   0, 6,   1, 0},
        {"Hazard type",    "hazard",  0, 1,   1, 0},
        {"Seed (0=rand)",  "seed",    0, 999, 1, 0},
    };

    inline constexpr const char* PATTERNS[] = {
        "Spike Row", "Stairs Up", "Stairs Down", "Platforms", "Random Course"
    };
    // Object IDs. Edit these lists to use other objects.
    inline constexpr int BLOCKS[]  = {1, 2, 3, 4, 5, 6, 7};
    inline constexpr int HAZARDS[] = {8, 39};

    inline std::array<int, ParamCount>& values() {
        static std::array<int, ParamCount> v = [] {
            std::array<int, ParamCount> a{};
            for (int i = 0; i < ParamCount; i++)
                a[i] = Mod::get()->getSavedValue<int>(INFO[i].key, INFO[i].def);
            return a;
        }();
        return v;
    }

    // ---------- Generation ----------
    struct Cell { int id; int col; int row; };

    struct Build {
        std::vector<Ref<GameObject>> objs;
        float startX = 15.f;
    };

    inline std::vector<Build>& history() {
        static std::vector<Build> h;
        return h;
    }

    inline std::vector<Cell> generate() {
        auto& v = values();
        int len = v[Length], sp = v[Spacing], h = v[Height];
        int block = BLOCKS[v[Block]], hazard = HAZARDS[v[Hazard]];
        std::vector<Cell> out;

        switch (v[Pattern]) {
            case 0: // Spike row
                for (int c = 0; c < len; c += sp + 1) out.push_back({hazard, c, 0});
                break;
            case 1: // Stairs up
                for (int c = 0; c < len; c++) {
                    int height = std::min(1 + c / sp, h);
                    for (int k = 0; k < height; k++) out.push_back({block, c, k});
                }
                break;
            case 2: // Stairs down
                for (int c = 0; c < len; c++) {
                    int height = std::max(1, h - c / sp);
                    for (int k = 0; k < height; k++) out.push_back({block, c, k});
                }
                break;
            case 3: // Floating platforms
                for (int s = 0; s < len; s += 3 + sp)
                    for (int c = s; c < std::min(s + 3, len); c++)
                        out.push_back({block, c, h});
                break;
            case 4: { // Random course
                std::mt19937 rng(v[Seed] ? (unsigned)v[Seed] : std::random_device{}());
                for (int c = 0; c < len; c += sp + 1) {
                    switch (rng() % 5) {
                        case 0: out.push_back({hazard, c, 0}); break;
                        case 1:
                            out.push_back({hazard, c, 0});
                            if (c + 1 < len) out.push_back({hazard, c + 1, 0});
                            c++;
                            break;
                        case 2: out.push_back({block, c, 0}); break;
                        case 3:
                            out.push_back({block, c, 0});
                            out.push_back({hazard, c, 1});
                            break;
                        default: break; // gap
                    }
                }
                break;
            }
        }
        return out;
    }

    inline LevelEditorLayer* currentEditor() {
        auto scene = CCDirector::get()->getRunningScene();
        return scene ? scene->getChildByType<LevelEditorLayer>(0) : nullptr;
    }

    // Left edge of the screen, snapped to the block grid
    inline float cameraStartX(LevelEditorLayer* e) {
        auto layer = e->m_objectLayer;
        float x = -layer->getPositionX() / layer->getScale();
        return std::floor(x / 30.f) * 30.f + 15.f;
    }

    inline Build place(LevelEditorLayer* e, std::vector<Cell> const& cells, float startX) {
        Build b;
        b.startX = startX;
        for (auto& c : cells) {
            auto obj = e->createObject(c.id, {startX + c.col * 30.f, 15.f + c.row * 30.f}, false);
            if (obj) b.objs.push_back(obj);
        }
        return b;
    }

    inline int removeBuild(LevelEditorLayer* e, Build& b) {
        int n = 0;
        for (auto& o : b.objs) {
            // skip anything the user already deleted by hand
            if (e->m_objects && e->m_objects->containsObject(o.data())) {
                e->removeObject(o.data(), true);
                n++;
            }
        }
        b.objs.clear();
        return n;
    }
}

// ---------- The popup ----------
class AutoBuildPopup : public Popup<> {
protected:
    std::array<CCLabelBMFont*, autobuild::ParamCount> m_valueLabels{};

    bool setup() override {
        using namespace autobuild;
        this->setTitle("Auto Build");
        auto size = m_mainLayer->getContentSize();

        auto menu = CCMenu::create();
        menu->setPosition({0, 0});
        m_mainLayer->addChild(menu);

        for (int i = 0; i < ParamCount; i++) {
            float y = size.height - 55.f - i * 26.f;

            auto name = CCLabelBMFont::create(INFO[i].name, "bigFont.fnt");
            name->setScale(0.45f);
            name->setAnchorPoint({0.f, 0.5f});
            name->setPosition({20.f, y});
            m_mainLayer->addChild(name);

            auto minus = ButtonSprite::create("-");
            minus->setScale(0.6f);
            auto minusBtn = CCMenuItemSpriteExtra::create(minus, this, menu_selector(AutoBuildPopup::onAdjust));
            minusBtn->setTag(i * 2);
            minusBtn->setPosition({185.f, y});
            menu->addChild(minusBtn);

            auto plus = ButtonSprite::create("+");
            plus->setScale(0.6f);
            auto plusBtn = CCMenuItemSpriteExtra::create(plus, this, menu_selector(AutoBuildPopup::onAdjust));
            plusBtn->setTag(i * 2 + 1);
            plusBtn->setPosition({315.f, y});
            menu->addChild(plusBtn);

            m_valueLabels[i] = CCLabelBMFont::create("", "bigFont.fnt");
            m_valueLabels[i]->setPosition({250.f, y});
            m_mainLayer->addChild(m_valueLabels[i]);
        }
        refreshLabels();

        struct Btn { const char* text; SEL_MenuHandler cb; float x; };
        Btn btns[] = {
            {"Build",   menu_selector(AutoBuildPopup::onBuild),   55.f},
            {"Rebuild", menu_selector(AutoBuildPopup::onRebuild), 140.f},
            {"Undo",    menu_selector(AutoBuildPopup::onUndo),    220.f},
            {"Clear",   menu_selector(AutoBuildPopup::onClear),   300.f},
        };
        for (auto& b : btns) {
            auto spr = ButtonSprite::create(b.text);
            spr->setScale(0.6f);
            auto item = CCMenuItemSpriteExtra::create(spr, this, b.cb);
            item->setPosition({b.x, 28.f});
            menu->addChild(item);
        }
        return true;
    }

    void refreshLabels() {
        using namespace autobuild;
        auto& v = values();
        for (int i = 0; i < ParamCount; i++) {
            std::string text;
            if (i == Pattern) text = PATTERNS[v[i]];
            else if (i == Block) text = fmt::format("ID {}", BLOCKS[v[i]]);
            else if (i == Hazard) text = fmt::format("ID {}", HAZARDS[v[i]]);
            else text = std::to_string(v[i]);
            m_valueLabels[i]->setString(text.c_str());
            m_valueLabels[i]->limitLabelWidth(100.f, 0.45f, 0.2f);
        }
    }

    void onAdjust(CCObject* sender) {
        using namespace autobuild;
        int tag = static_cast<CCNode*>(sender)->getTag();
        int i = tag / 2;
        int dir = (tag % 2) ? 1 : -1;
        int nv = values()[i] + dir * INFO[i].step;
        if (nv > INFO[i].max) nv = INFO[i].min;
        if (nv < INFO[i].min) nv = INFO[i].max;
        values()[i] = nv;
        Mod::get()->setSavedValue<int>(INFO[i].key, nv);
        refreshLabels();
    }

    void onBuild(CCObject*) {
        using namespace autobuild;
        auto e = currentEditor();
        if (!e) return (void)Notification::create("Open the level editor first", NotificationIcon::Error)->show();
        auto cells = generate();
        auto b = place(e, cells, cameraStartX(e));
        int n = (int)b.objs.size();
        history().push_back(std::move(b));
        Notification::create(fmt::format("Built {} objects", n), NotificationIcon::Success)->show();
    }

    // Edit workflow: change settings, then Rebuild to replace the last build in place
    void onRebuild(CCObject*) {
        using namespace autobuild;
        auto e = currentEditor();
        if (!e) return (void)Notification::create("Open the level editor first", NotificationIcon::Error)->show();
        float startX = cameraStartX(e);
        if (!history().empty()) {
            startX = history().back().startX;
            removeBuild(e, history().back());
            history().pop_back();
        }
        auto b = place(e, generate(), startX);
        int n = (int)b.objs.size();
        history().push_back(std::move(b));
        Notification::create(fmt::format("Rebuilt: {} objects", n), NotificationIcon::Success)->show();
    }

    void onUndo(CCObject*) {
        using namespace autobuild;
        auto e = currentEditor();
        if (!e || history().empty())
            return (void)Notification::create("Nothing to undo", NotificationIcon::Warning)->show();
        int n = removeBuild(e, history().back());
        history().pop_back();
        Notification::create(fmt::format("Removed {} objects", n), NotificationIcon::Success)->show();
    }

    void onClear(CCObject*) {
        using namespace autobuild;
        auto e = currentEditor();
        if (!e || history().empty())
            return (void)Notification::create("Nothing to clear", NotificationIcon::Warning)->show();
        int n = 0;
        for (auto& b : history()) n += removeBuild(e, b);
        history().clear();
        Notification::create(fmt::format("Cleared {} objects", n), NotificationIcon::Success)->show();
    }

public:
    static AutoBuildPopup* create() {
        auto ret = new AutoBuildPopup();
        if (ret->initAnchored(360.f, 270.f)) {
            ret->autorelease();
            return ret;
        }
        CC_SAFE_DELETE(ret);
        return nullptr;
    }
};
