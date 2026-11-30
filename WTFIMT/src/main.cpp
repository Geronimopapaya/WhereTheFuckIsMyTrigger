// WTFIMT - "Where The F... Is My Trigger"
// Busca triggers en el editor por grupo / Item ID y salta hasta ellos.

#include <Geode/Geode.hpp>
#include <Geode/modify/EditorUI.hpp>

using namespace geode::prelude;

namespace {
    // Nombres de los triggers mas comunes. El resto se muestra como "Objeto ID xxxx".
    std::string triggerName(int id) {
        switch (id) {
            case 899: return "Color";
            case 901: return "Move";
            case 1006: return "Pulse";
            case 1007: return "Alpha";
            case 1049: return "Toggle";
            case 1268: return "Spawn";
            case 1346: return "Rotate";
            case 1347: return "Follow";
            case 1520: return "Shake";
            case 1595: return "Touch";
            case 1611: return "Count";
            case 1616: return "Stop";
            case 1811: return "Instant Count";
            case 1812: return "On Death";
            case 1815: return "Collision";
            case 1912: return "Random";
            case 1913: return "Camera Zoom";
            case 1914: return "Camera Static";
            case 1916: return "Camera Offset";
            case 1932: return "Player Control";
            case 1935: return "Time Warp";
            case 2066: return "Gravity";
            case 2067: return "Scale";
            case 2903: return "Gradient";
            case 3600: return "End";
            default: return fmt::format("Objeto ID {}", id);
        }
    }

    struct Hit {
        Ref<EffectGameObject> obj;
        std::string text;
    };

    std::string s_lastQuery;
}

class FindTriggerPopup : public Popup {
protected:
    EditorUI* m_ui = nullptr;
    TextInput* m_input = nullptr;
    ScrollLayer* m_list = nullptr;
    CCLabelBMFont* m_status = nullptr;

    static constexpr float W = 320.f;
    static constexpr float H = 250.f;
    static constexpr float LIST_W = 280.f;
    static constexpr float LIST_H = 150.f;

    bool init(EditorUI* ui) {
        if (!Popup::init(W, H)) return false;
        m_ui = ui;
        this->setTitle("WTFIMT - Buscar trigger");

        m_input = TextInput::create(110.f, "Grupo / ID");
        m_input->setCommonFilter(CommonFilter::Uint);
        m_input->setString(s_lastQuery);
        m_mainLayer->addChildAtPosition(m_input, Anchor::Top, {-45.f, -55.f});

        auto btnSpr = ButtonSprite::create("Buscar", "bigFont.fnt", "GJ_button_01.png", .7f);
        auto btn = CCMenuItemSpriteExtra::create(btnSpr, this, menu_selector(FindTriggerPopup::onSearch));
        m_buttonMenu->addChildAtPosition(btn, Anchor::Top, {60.f, -55.f});

        m_status = CCLabelBMFont::create("Escribe un numero y pulsa Buscar", "chatFont.fnt");
        m_status->setScale(.7f);
        m_mainLayer->addChildAtPosition(m_status, Anchor::Top, {0.f, -85.f});

        m_list = ScrollLayer::create({LIST_W, LIST_H});
        m_list->m_contentLayer->setLayout(ScrollLayer::createDefaultListLayout(3.f));
        m_mainLayer->addChildAtPosition(m_list, Anchor::Bottom, {-LIST_W / 2.f, 15.f});

        auto bg = CCScale9Sprite::create("square02b_001.png", {0, 0, 80, 80});
        bg->setColor({0, 0, 0});
        bg->setOpacity(90);
        bg->setScale(.5f);
        bg->setContentSize({LIST_W * 2.f, LIST_H * 2.f});
        m_mainLayer->addChildAtPosition(bg, Anchor::Bottom, {0.f, 15.f + LIST_H / 2.f});
        bg->setZOrder(m_list->getZOrder() - 1);

        if (!s_lastQuery.empty()) this->search(s_lastQuery);
        return true;
    }

    void onSearch(CCObject*) {
        this->search(std::string(m_input->getString()));
    }

    void search(std::string const& query) {
        s_lastQuery = query;
        auto parsed = geode::utils::numFromString<int>(query);
        m_list->m_contentLayer->removeAllChildren();

        if (!parsed || parsed.unwrap() <= 0) {
            m_status->setString("Escribe un numero valido (> 0)");
            m_list->m_contentLayer->updateLayout();
            return;
        }
        int n = parsed.unwrap();

        std::vector<Hit> hits;
        auto lel = m_ui->m_editorLayer;
        for (auto obj : CCArrayExt<GameObject*>(lel->m_objects)) {
            auto eo = typeinfo_cast<EffectGameObject*>(obj);
            if (!eo) continue;

            std::vector<std::string> reasons;
            if (eo->m_targetGroupID == n) reasons.push_back("Grupo objetivo");
            if (eo->m_centerGroupID == n) reasons.push_back("Grupo centro");
            if (eo->m_itemID == n) reasons.push_back("Item ID");
            if (eo->m_itemID2 == n) reasons.push_back("Item ID 2");
            if (reasons.empty()) continue;

            std::string joined;
            for (size_t i = 0; i < reasons.size(); i++) {
                if (i) joined += "/";
                joined += reasons[i];
            }

            auto pos = eo->getPosition();
            hits.push_back({
                Ref<EffectGameObject>(eo),
                fmt::format("{} - {} - X {}", triggerName(eo->m_objectID),
                    joined, static_cast<int>(pos.x))
            });
        }

        std::sort(hits.begin(), hits.end(), [](Hit const& a, Hit const& b) {
            return a.obj->getPositionX() < b.obj->getPositionX();
        });

        if (hits.empty()) {
            m_status->setString(fmt::format("No hay triggers con {}", n).c_str());
        } else {
            m_status->setString(fmt::format("{} resultado(s) para {}", hits.size(), n).c_str());
        }

        for (auto& hit : hits) {
            auto row = CCMenu::create();
            row->setContentSize({LIST_W, 30.f});
            auto spr = ButtonSprite::create(hit.text.c_str(), 270, 0, .45f, true, "bigFont.fnt", "GJ_button_04.png");
            auto item = CCMenuItemSpriteExtra::create(spr, this, menu_selector(FindTriggerPopup::onGoTo));
            item->setUserObject("target", hit.obj);
            row->addChildAtPosition(item, Anchor::Center);
            m_list->m_contentLayer->addChild(row);
        }
        m_list->m_contentLayer->updateLayout();
        m_list->scrollToTop();
        // los menus se crean tras show(): hay que ajustar su prioridad de toque
        handleTouchPriority(this, true);
    }

    void onGoTo(CCObject* sender) {
        auto obj = static_cast<EffectGameObject*>(
            static_cast<CCNode*>(sender)->getUserObject("target")
        );
        if (!obj) return;

        auto lel = m_ui->m_editorLayer;
        auto layer = lel->m_objectLayer;
        auto win = CCDirector::get()->getWinSize();
        float s = layer->getScale();
        auto p = obj->getPosition();

        // centrar la camara del editor en el trigger (un poco mas arriba por la barra de abajo)
        layer->setPosition(ccp(win.width / 2.f - p.x * s, win.height / 2.f + 30.f - p.y * s));
        m_ui->constrainGameLayerPosition();

        m_ui->deselectAll();
        m_ui->selectObject(obj, true);
        m_ui->updateButtons();

        this->onClose(nullptr);
    }

public:
    static FindTriggerPopup* create(EditorUI* ui) {
        auto ret = new FindTriggerPopup();
        if (ret->init(ui)) {
            ret->autorelease();
            return ret;
        }
        delete ret;
        return nullptr;
    }
};

class $modify(WTFEditorUI, EditorUI) {
    bool init(LevelEditorLayer* lel) {
        if (!EditorUI::init(lel)) return false;

        auto win = CCDirector::get()->getWinSize();
        auto menu = CCMenu::create();
        menu->setPosition({0.f, 0.f});

        auto spr = ButtonSprite::create("Find Trigger", "bigFont.fnt", "GJ_button_04.png", .6f);
        spr->setScale(.7f);
        auto btn = CCMenuItemSpriteExtra::create(spr, this, menu_selector(WTFEditorUI::onFindTrigger));
        btn->setPosition({70.f, win.height - 70.f});
        menu->addChild(btn);

        this->addChild(menu, 100);
        return true;
    }

    void onFindTrigger(CCObject*) {
        FindTriggerPopup::create(this)->show();
    }
};
