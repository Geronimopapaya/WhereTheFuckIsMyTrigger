// WTFIMT - "Where The F... Is My Trigger"
// Busca triggers en el editor por grupo / Item ID y salta hasta ellos.

#include <Geode/Geode.hpp>
#include <Geode/modify/EditorUI.hpp>

using namespace geode::prelude;

namespace {
    // Nombres de los triggers mas comunes. El resto se muestra como "ID xxxx".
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
            default: return fmt::format("ID {}", id);
        }
    }

    // Reduce la escala de un texto para que quepa en un ancho maximo.
    void fitLabel(CCLabelBMFont* label, float maxWidth, float maxScale) {
        float w = label->getContentSize().width;
        float s = maxScale;
        if (w > 0.f && w * s > maxWidth) s = maxWidth / w;
        label->setScale(s);
    }

    std::string s_lastQuery;
}

class FindTriggerPopup : public Popup {
protected:
    static constexpr float W = 340.f;
    static constexpr float H = 250.f;
    static constexpr float LIST_W = 310.f;
    static constexpr float LIST_H = 160.f;
    static constexpr int COLS = 4;
    static constexpr float CELL_W = 70.f;
    static constexpr float CELL_H = 66.f;
    static constexpr float GAP = 6.f;

    EditorUI* m_ui = nullptr;
    TextInput* m_input = nullptr;
    ScrollLayer* m_list = nullptr;
    CCLabelBMFont* m_status = nullptr;
    std::vector<Ref<EffectGameObject>> m_hits;

    bool init(EditorUI* ui) {
        if (!Popup::init(W, H)) return false;
        m_ui = ui;
        this->setTitle("Find Trigger");

        m_input = TextInput::create(110.f, "Grupo / ID");
        m_input->setCommonFilter(CommonFilter::Uint);
        m_input->setMaxCharCount(5);
        m_input->setCallback([this](std::string const& text) {
            this->search(text);
        });
        m_mainLayer->addChildAtPosition(m_input, Anchor::Top, {0.f, -50.f});

        m_status = CCLabelBMFont::create("Escribe un grupo o Item ID", "chatFont.fnt");
        m_status->setScale(.7f);
        m_mainLayer->addChildAtPosition(m_status, Anchor::Top, {0.f, -78.f});

        // fondo oscuro de la lista
        auto bg = CCScale9Sprite::create("square02b_001.png", {0, 0, 80, 80});
        bg->setColor({0, 0, 0});
        bg->setOpacity(90);
        bg->setContentSize({LIST_W, LIST_H});
        m_mainLayer->addChildAtPosition(bg, Anchor::Bottom, {0.f, 15.f + LIST_H / 2.f});

        m_list = ScrollLayer::create({LIST_W, LIST_H});
        m_mainLayer->addChildAtPosition(m_list, Anchor::Bottom, {-LIST_W / 2.f, 15.f});

        if (!s_lastQuery.empty()) {
            m_input->setString(s_lastQuery);
            this->search(s_lastQuery);
        }
        m_input->focus();
        return true;
    }

    void search(std::string const& query) {
        s_lastQuery = query;
        m_hits.clear();
        auto content = m_list->m_contentLayer;
        content->removeAllChildren();
        content->setContentSize({LIST_W, LIST_H});

        auto parsed = geode::utils::numFromString<int>(query);
        if (!parsed || parsed.unwrap() <= 0) {
            m_status->setString("Escribe un grupo o Item ID");
            m_list->scrollToTop();
            return;
        }
        int n = parsed.unwrap();

        struct Hit {
            Ref<EffectGameObject> obj;
            std::string reason;
        };
        std::vector<Hit> hits;

        auto lel = m_ui->m_editorLayer;
        for (auto obj : CCArrayExt<GameObject*>(lel->m_objects)) {
            auto eo = typeinfo_cast<EffectGameObject*>(obj);
            if (!eo) continue;

            std::string reason;
            if (eo->m_targetGroupID == n) reason = "";
            else if (eo->m_centerGroupID == n) reason = "Centro";
            else if (eo->m_itemID == n || eo->m_itemID2 == n) reason = "Item";
            else continue;

            hits.push_back({Ref<EffectGameObject>(eo), reason});
        }

        std::sort(hits.begin(), hits.end(), [](Hit const& a, Hit const& b) {
            return a.obj->getPositionX() < b.obj->getPositionX();
        });

        if (hits.empty()) {
            m_status->setString(fmt::format("No hay triggers con {}", n).c_str());
            m_list->scrollToTop();
            return;
        }
        m_status->setString(fmt::format("{} trigger(s) con {}", hits.size(), n).c_str());

        int rows = (static_cast<int>(hits.size()) + COLS - 1) / COLS;
        float contentH = std::max(LIST_H, rows * (CELL_H + GAP) + GAP);
        content->setContentSize({LIST_W, contentH});

        float usedW = COLS * CELL_W + (COLS - 1) * GAP;
        float leftPad = (LIST_W - usedW) / 2.f;

        auto menu = CCMenu::create();
        menu->setPosition({0.f, 0.f});
        menu->setContentSize({LIST_W, contentH});
        content->addChild(menu);

        for (size_t i = 0; i < hits.size(); i++) {
            auto& hit = hits[i];
            m_hits.push_back(hit.obj);

            auto node = CCNode::create();
            node->setContentSize({CELL_W, CELL_H});

            auto cellBg = CCScale9Sprite::create("square02b_001.png", {0, 0, 80, 80});
            cellBg->setColor({100, 56, 33});
            cellBg->setContentSize({CELL_W, CELL_H});
            cellBg->setPosition({CELL_W / 2.f, CELL_H / 2.f});
            node->addChild(cellBg);

            // icono del trigger (el mismo sprite que usa el editor para ese objeto)
            CCSprite* icon = nullptr;
            if (auto frame = ObjectToolbox::sharedState()->intKeyToFrame(hit.obj->m_objectID)) {
                icon = CCSprite::createWithSpriteFrameName(frame);
            }
            if (icon) {
                float w = icon->getContentSize().width;
                float h = icon->getContentSize().height;
                float s = (w > 0.f && h > 0.f) ? std::min(30.f / w, 30.f / h) : 1.f;
                icon->setScale(s);
                icon->setPosition({CELL_W / 2.f, CELL_H - 20.f});
                node->addChild(icon);
            }

            auto name = CCLabelBMFont::create(triggerName(hit.obj->m_objectID).c_str(), "bigFont.fnt");
            fitLabel(name, CELL_W - 8.f, .35f);
            name->setPosition({CELL_W / 2.f, 22.f});
            node->addChild(name);

            std::string info = fmt::format("X {}", static_cast<int>(hit.obj->getPositionX()));
            if (!hit.reason.empty()) info = hit.reason + " - " + info;
            auto infoLabel = CCLabelBMFont::create(info.c_str(), "bigFont.fnt");
            infoLabel->setColor({220, 220, 220});
            fitLabel(infoLabel, CELL_W - 8.f, .25f);
            infoLabel->setPosition({CELL_W / 2.f, 9.f});
            node->addChild(infoLabel);

            auto item = CCMenuItemSpriteExtra::create(node, this, menu_selector(FindTriggerPopup::onGoTo));
            item->setTag(static_cast<int>(i));

            int col = static_cast<int>(i) % COLS;
            int row = static_cast<int>(i) / COLS;
            item->setPosition({
                leftPad + col * (CELL_W + GAP) + CELL_W / 2.f,
                contentH - GAP - row * (CELL_H + GAP) - CELL_H / 2.f
            });
            menu->addChild(item);
        }

        m_list->scrollToTop();
        // los menus se crean despues de show(): ajustar prioridad de toque
        handleTouchPriority(this, true);
    }

    void onGoTo(CCObject* sender) {
        int idx = static_cast<CCNode*>(sender)->getTag();
        if (idx < 0 || idx >= static_cast<int>(m_hits.size())) return;
        auto obj = m_hits[idx].data();
        if (!obj) return;

        auto lel = m_ui->m_editorLayer;
        auto layer = lel->m_objectLayer;
        auto win = CCDirector::get()->getWinSize();
        float s = layer->getScale();
        auto p = obj->getPosition();

        // centrar la camara del editor en el trigger (algo mas arriba por la barra inferior)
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
    static void onModify(auto& self) {
        // que nuestro codigo se ejecute despues de otros mods que recolocan botones
        (void) self.setHookPriorityPost("EditorUI::init", Priority::Late);
    }

    bool init(LevelEditorLayer* lel) {
        if (!EditorUI::init(lel)) return false;
        this->addFindTriggerButton();
        return true;
    }

    void addFindTriggerButton() {
        // Boton cuadrado, con el mismo tamano que el boton HSV, colocado a su izquierda
        auto hsv = m_editHSVBtn;
        if (!hsv || !hsv->getParent()) return;
        auto parent = hsv->getParent();

        auto size = hsv->getScaledContentSize();
        float side = std::min(size.width, size.height);
        if (side < 10.f) side = 40.f;

        auto bg = CCScale9Sprite::create("GJ_button_02.png", {0, 0, 40, 40});
        bg->setContentSize({side, side});
        bg->setPosition({side / 2.f, side / 2.f});

        auto label = CCLabelBMFont::create("FIND\nTRIGGER", "bigFont.fnt");
        fitLabel(label, side * .85f, .4f);
        label->setPosition({side / 2.f, side / 2.f});

        auto node = CCNode::create();
        node->setContentSize({side, side});
        node->addChild(bg);
        node->addChild(label);

        auto btn = CCMenuItemSpriteExtra::create(node, this, menu_selector(WTFEditorUI::onFindTrigger));
        btn->setID("find-trigger-button"_spr);

        // distancia entre columnas de botones (HSV -> Go To Layer)
        auto hp = hsv->getPosition();
        float dx = 0.f;
        if (m_goToLayerBtn && m_goToLayerBtn->getParent() == parent) {
            dx = std::abs(m_goToLayerBtn->getPositionX() - hp.x);
        }
        if (dx < 1.f) dx = side * 1.2f;

        btn->setPosition({hp.x - dx, hp.y});
        parent->addChild(btn);
    }

    void onFindTrigger(CCObject*) {
        FindTriggerPopup::create(this)->show();
    }
};
