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

    // Detalle corto para distinguir triggers del mismo tipo y grupo
    std::string triggerDetail(EffectGameObject* eo) {
        std::string d;
        if (eo->m_objectID == 901) {
            d = fmt::format("Mov {:.0f}, {:.0f}", eo->m_moveOffset.x, eo->m_moveOffset.y);
        } else if (eo->m_objectID == 1007) {
            d = fmt::format("Opacidad {:.2f}", eo->m_opacity);
        }
        if (eo->m_duration > 0.f) {
            if (!d.empty()) d += "  ";
            d += fmt::format("{:.2f}s", eo->m_duration);
        }
        return d;
    }

    std::string s_lastQuery;
}

class FindTriggerPopup : public Popup {
protected:
    static constexpr float W = 340.f;
    static constexpr float H = 290.f;
    static constexpr float LIST_W = 310.f;
    static constexpr float LIST_H = 170.f;
    static constexpr float ROW_W = 298.f;
    static constexpr float ROW_H = 32.f;
    static constexpr float ROW_GAP = 4.f;
    static constexpr size_t MAX_ROWS = 300;

    EditorUI* m_ui = nullptr;
    TextInput* m_input = nullptr;
    ScrollLayer* m_list = nullptr;
    CCLabelBMFont* m_status = nullptr;
    std::vector<Ref<EffectGameObject>> m_hits;

    struct Entry {
        Ref<EffectGameObject> obj;
        int number;      // grupo / Item ID / canal de color del trigger (0 = ninguno)
        char kind;       // 'G' grupo, 'I' item, 'C' canal de color
    };

    bool init(EditorUI* ui) {
        if (!Popup::init(W, H)) return false;
        m_ui = ui;
        this->setTitle("Find Trigger");

        // fondo oscuro de la lista (se anade primero para que quede por debajo de todo)
        auto bg = CCScale9Sprite::create("square02b_001.png", {0, 0, 80, 80});
        bg->setColor({0, 0, 0});
        bg->setOpacity(90);
        bg->setContentSize({LIST_W, LIST_H});
        m_mainLayer->addChildAtPosition(bg, Anchor::Bottom, {0.f, 14.f + LIST_H / 2.f});

        m_input = TextInput::create(110.f, "Grupo / ID");
        m_input->setCommonFilter(CommonFilter::Uint);
        m_input->setMaxCharCount(5);
        m_input->setCallback([this](std::string const& text) {
            this->search(text);
        });
        m_mainLayer->addChildAtPosition(m_input, Anchor::Top, {0.f, -50.f});

        m_status = CCLabelBMFont::create("", "chatFont.fnt");
        m_status->setScale(.65f);
        m_mainLayer->addChildAtPosition(m_status, Anchor::Top, {0.f, -76.f});

        // cabecera de columnas
        float left = -LIST_W / 2.f + (LIST_W - ROW_W) / 2.f;
        this->addHeader("Trigger", left + 34.f, true);
        this->addHeader("Grupo", left + 135.f, false);
        this->addHeader("Posicion", left + ROW_W - 68.f, false);

        m_list = ScrollLayer::create({LIST_W, LIST_H});
        m_mainLayer->addChildAtPosition(m_list, Anchor::Bottom, {-LIST_W / 2.f, 14.f});

        if (!s_lastQuery.empty()) m_input->setString(s_lastQuery);
        this->search(s_lastQuery);
        m_input->focus();
        return true;
    }

    void addHeader(char const* text, float x, bool alignLeft) {
        auto label = CCLabelBMFont::create(text, "bigFont.fnt");
        label->setScale(.28f);
        label->setColor({255, 200, 80});
        if (alignLeft) label->setAnchorPoint({0.f, .5f});
        m_mainLayer->addChildAtPosition(label, Anchor::Top, {x, -94.f});
    }

    // Que numero identifica a cada trigger
    static Entry makeEntry(EffectGameObject* eo) {
        Entry e{Ref<EffectGameObject>(eo), 0, 'G'};
        switch (eo->m_objectID) {
            case 1611:  // Count
            case 1811:  // Instant Count
                e.number = eo->m_itemID;
                e.kind = 'I';
                break;
            case 899:   // Color
                e.number = eo->m_targetColor;
                e.kind = 'C';
                break;
            default:
                e.number = eo->m_targetGroupID;
                e.kind = 'G';
                break;
        }
        return e;
    }

    void search(std::string const& query) {
        s_lastQuery = query;
        m_hits.clear();
        auto content = m_list->m_contentLayer;
        content->removeAllChildren();

        bool hasFilter = false;
        int filter = 0;
        if (!query.empty()) {
            auto parsed = geode::utils::numFromString<int>(query);
            if (parsed) {
                hasFilter = true;
                filter = parsed.unwrap();
            }
        }

        std::vector<Entry> entries;
        auto lel = m_ui->m_editorLayer;
        for (auto obj : CCArrayExt<GameObject*>(lel->m_objects)) {
            auto eo = typeinfo_cast<EffectGameObject*>(obj);
            if (!eo || !eo->m_isTrigger) continue;

            auto entry = makeEntry(eo);
            if (hasFilter && entry.number != filter) continue;
            entries.push_back(std::move(entry));
        }

        // orden: por numero (los que no tienen numero, al final), luego de izquierda a derecha
        std::sort(entries.begin(), entries.end(), [](Entry const& a, Entry const& b) {
            bool aNone = a.number <= 0, bNone = b.number <= 0;
            if (aNone != bNone) return bNone;
            if (a.number != b.number) return a.number < b.number;
            if (a.obj->getPositionX() != b.obj->getPositionX())
                return a.obj->getPositionX() < b.obj->getPositionX();
            return a.obj->getPositionY() < b.obj->getPositionY();
        });

        size_t total = entries.size();
        size_t shown = std::min(total, MAX_ROWS);

        if (total == 0) {
            m_status->setString(hasFilter
                ? fmt::format("No hay triggers con el numero {}", filter).c_str()
                : "No hay triggers en el nivel");
        } else if (hasFilter) {
            m_status->setString(fmt::format("{} trigger(s) con el numero {}", total, filter).c_str());
        } else if (shown < total) {
            m_status->setString(fmt::format("{} triggers - mostrando {} (escribe un numero para filtrar)", total, shown).c_str());
        } else {
            m_status->setString(fmt::format("{} triggers en el nivel", total).c_str());
        }

        float contentH = std::max(LIST_H, shown * (ROW_H + ROW_GAP) + ROW_GAP);
        content->setContentSize({LIST_W, contentH});

        auto menu = CCMenu::create();
        menu->setPosition({0.f, 0.f});
        menu->setContentSize({LIST_W, contentH});
        content->addChild(menu);

        for (size_t i = 0; i < shown; i++) {
            auto& entry = entries[i];
            auto eo = entry.obj.data();
            m_hits.push_back(entry.obj);

            auto node = CCNode::create();
            node->setContentSize({ROW_W, ROW_H});

            auto rowBg = CCScale9Sprite::create("square02b_001.png", {0, 0, 80, 80});
            rowBg->setColor({100, 56, 33});
            rowBg->setContentSize({ROW_W, ROW_H});
            rowBg->setPosition({ROW_W / 2.f, ROW_H / 2.f});
            node->addChild(rowBg);

            // icono del trigger
            if (auto frame = ObjectToolbox::sharedState()->intKeyToFrame(eo->m_objectID)) {
                if (auto icon = CCSprite::createWithSpriteFrameName(frame)) {
                    float w = icon->getContentSize().width;
                    float h = icon->getContentSize().height;
                    float s = (w > 0.f && h > 0.f) ? std::min(24.f / w, 24.f / h) : 1.f;
                    icon->setScale(s);
                    icon->setPosition({18.f, ROW_H / 2.f});
                    node->addChild(icon);
                }
            }

            // nombre
            auto name = CCLabelBMFont::create(triggerName(eo->m_objectID).c_str(), "bigFont.fnt");
            name->setAnchorPoint({0.f, .5f});
            fitLabel(name, 80.f, .4f);
            name->setPosition({34.f, ROW_H / 2.f});
            node->addChild(name);

            // numero (grupo / item / canal)
            std::string numText;
            if (entry.number <= 0) numText = "-";
            else if (entry.kind == 'I') numText = fmt::format("Item {}", entry.number);
            else if (entry.kind == 'C') numText = fmt::format("Col {}", entry.number);
            else numText = std::to_string(entry.number);
            auto num = CCLabelBMFont::create(numText.c_str(), "bigFont.fnt");
            num->setColor({255, 215, 0});
            fitLabel(num, 60.f, .6f);
            num->setPosition({135.f, ROW_H / 2.f});
            node->addChild(num);

            // posicion + detalle
            auto detail = triggerDetail(eo);
            auto pos = CCLabelBMFont::create(
                fmt::format("X {}  Y {}", static_cast<int>(eo->getPositionX()),
                    static_cast<int>(eo->getPositionY())).c_str(), "bigFont.fnt");
            fitLabel(pos, 110.f, .3f);
            pos->setPosition({ROW_W - 68.f, detail.empty() ? ROW_H / 2.f : ROW_H / 2.f + 6.f});
            node->addChild(pos);
            if (!detail.empty()) {
                auto det = CCLabelBMFont::create(detail.c_str(), "bigFont.fnt");
                det->setColor({200, 230, 255});
                fitLabel(det, 110.f, .26f);
                det->setPosition({ROW_W - 68.f, ROW_H / 2.f - 7.f});
                node->addChild(det);
            }

            auto item = CCMenuItemSpriteExtra::create(node, this, menu_selector(FindTriggerPopup::onGoTo));
            item->m_scaleMultiplier = 1.03f;
            item->setTag(static_cast<int>(i));
            item->setPosition({
                LIST_W / 2.f,
                contentH - ROW_GAP - static_cast<float>(i) * (ROW_H + ROW_GAP) - ROW_H / 2.f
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
        // Boton cuadrado a la izquierda del boton HSV, mismo tamano visible que los demas
        auto hsv = m_editHSVBtn;
        if (!hsv || !hsv->getParent()) return;
        auto parent = hsv->getParent();

        auto hp = hsv->getPosition();

        // distancia entre columnas de botones (HSV -> Go To Layer)
        float dx = 0.f;
        if (m_goToLayerBtn && m_goToLayerBtn->getParent() == parent) {
            dx = std::abs(m_goToLayerBtn->getPositionX() - hp.x);
        }
        auto hsvSize = hsv->getScaledContentSize();
        float side;
        if (dx > 1.f) {
            side = dx * .82f;   // los botones del editor ocupan ~82% del espacio entre columnas
        } else {
            side = std::min(hsvSize.width, hsvSize.height) * .77f;
            dx = side * 1.2f;
        }
        if (side < 10.f) side = 36.f;

        auto bg = CCScale9Sprite::create("GJ_button_02.png", {0, 0, 40, 40});
        bg->setContentSize({side, side});
        bg->setPosition({side / 2.f, side / 2.f});

        // dos textos independientes para que queden bien centrados
        auto line1 = CCLabelBMFont::create("FIND", "bigFont.fnt");
        fitLabel(line1, side * .8f, .5f);
        line1->setPosition({side / 2.f, side * .62f});

        auto line2 = CCLabelBMFont::create("TRIGGER", "bigFont.fnt");
        fitLabel(line2, side * .8f, .5f);
        line2->setPosition({side / 2.f, side * .36f});

        auto node = CCNode::create();
        node->setContentSize({side, side});
        node->addChild(bg);
        node->addChild(line1);
        node->addChild(line2);

        auto btn = CCMenuItemSpriteExtra::create(node, this, menu_selector(WTFEditorUI::onFindTrigger));
        btn->setID("find-trigger-button"_spr);
        btn->setPosition({hp.x - dx, hp.y});
        parent->addChild(btn);
    }

    void onFindTrigger(CCObject*) {
        FindTriggerPopup::create(this)->show();
    }
};
