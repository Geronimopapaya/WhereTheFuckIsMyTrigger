// WTFIMT - "Where The F... Is My Trigger"
// Busca triggers en el editor por grupo / Item ID y salta hasta ellos.

#include <Geode/Geode.hpp>
#include <Geode/modify/EditorUI.hpp>

using namespace geode::prelude;

namespace {
    // Nombres de triggers conocidos. El resto se muestra como "Trigger <id>".
    std::string triggerName(int id) {
        switch (id) {
            case 29: return "BG Color";
            case 30: return "Ground Color";
            case 32: return "Enable Trail";
            case 33: return "Disable Trail";
            case 104: return "Line Color";
            case 105: return "Object Color";
            case 221: return "Color 1";
            case 717: return "Color 2";
            case 718: return "Color 3";
            case 743: return "Color 4";
            case 744: return "3DL Color";
            case 899: return "Color";
            case 901: return "Move";
            case 1006: return "Pulse";
            case 1007: return "Alpha";
            case 1049: return "Toggle";
            case 1268: return "Spawn";
            case 1346: return "Rotate";
            case 1347: return "Follow";
            case 1520: return "Shake";
            case 1585: return "Animate";
            case 1595: return "Touch";
            case 1611: return "Count";
            case 1616: return "Stop";
            case 1811: return "Instant Count";
            case 1812: return "On Death";
            case 1814: return "Follow Player Y";
            case 1815: return "Collision";
            case 1818: return "BG Effect On";
            case 1819: return "BG Effect Off";
            case 1912: return "Random";
            case 1913: return "Camera Zoom";
            case 1914: return "Camera Static";
            case 1916: return "Camera Offset";
            case 1917: return "Reverse";
            case 1932: return "Player Control";
            case 1934: return "Song";
            case 1935: return "Time Warp";
            case 2015: return "Camera Rotate";
            case 2016: return "Camera Guide";
            case 2062: return "Camera Edge";
            case 2066: return "Gravity";
            case 2067: return "Scale";
            case 2068: return "Adv Random";
            case 2899: return "Options";
            case 2903: return "Gradient";
            case 2925: return "Camera Mode";
            case 3016: return "Adv Follow";
            case 3600: return "End";
            case 3602: return "SFX";
            case 3603: return "Edit SFX";
            case 3604: return "Event";
            case 3605: return "Edit Song";
            case 3607: return "Sequence";
            case 3608: return "Spawn Particle";
            case 3609: return "Instant Collision";
            case 3613: return "UI";
            case 3614: return "Time";
            case 3615: return "Time Event";
            case 3617: return "Time Control";
            case 3619: return "Item Edit";
            case 3620: return "Item Compare";
            case 3641: return "Persistent Item";
            default: return fmt::format("Trigger {}", id);
        }
    }

    // IDs que siempre se consideran triggers aunque el juego no los marque como tal
    bool isKnownTriggerID(int id) {
        switch (id) {
            case 29: case 30: case 32: case 33: case 104: case 105:
            case 221: case 717: case 718: case 743: case 744: case 899:
            case 901: case 1006: case 1007: case 1049: case 1268: case 1346:
            case 1347: case 1520: case 1585: case 1595: case 1611: case 1616:
            case 1811: case 1812: case 1814: case 1815: case 1818: case 1819:
            case 1912: case 1913: case 1914: case 1916: case 1917: case 1932:
            case 1934: case 1935: case 2015: case 2016: case 2062: case 2066:
            case 2067: case 2068: case 2899: case 2903: case 2925: case 3016:
            case 3600: case 3602: case 3603: case 3604: case 3605: case 3607:
            case 3608: case 3609: case 3613: case 3614: case 3615: case 3617:
            case 3619: case 3620: case 3641:
                return true;
            default:
                return false;
        }
    }

    bool isTriggerObject(GameObject* obj) {
        if (obj->m_isTrigger) return true;
        if (isKnownTriggerID(obj->m_objectID)) return true;
        // clases de objeto que son siempre triggers (camaras, song, sfx, timer, ...)
        return typeinfo_cast<CameraTriggerGameObject*>(obj)
            || typeinfo_cast<CountTriggerGameObject*>(obj)
            || typeinfo_cast<ChanceTriggerGameObject*>(obj)
            || typeinfo_cast<SequenceTriggerGameObject*>(obj)
            || typeinfo_cast<SFXTriggerGameObject*>(obj)
            || typeinfo_cast<TimerTriggerGameObject*>(obj)
            || typeinfo_cast<TransformTriggerGameObject*>(obj)
            || typeinfo_cast<ItemTriggerGameObject*>(obj)
            || typeinfo_cast<EndTriggerGameObject*>(obj)
            || typeinfo_cast<ArtTriggerGameObject*>(obj)
            || typeinfo_cast<SpawnTriggerGameObject*>(obj);
    }

    // Reduce la escala de un texto para que quepa en un ancho maximo.
    void fitLabel(CCLabelBMFont* label, float maxWidth, float maxScale) {
        float w = label->getContentSize().width;
        float s = maxScale;
        if (w > 0.f && w * s > maxWidth) s = maxWidth / w;
        label->setScale(s);
    }

    // Detalle corto para distinguir triggers del mismo tipo y grupo
    std::string triggerDetail(GameObject* obj) {
        auto eo = typeinfo_cast<EffectGameObject*>(obj);
        if (!eo) return "";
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

    // Icono de un trigger: el mismo boton que muestra el editor en su paleta
    // (incluye el circulo de color, etc.). Si falla, se usa el sprite suelto.
    CCNode* makeTriggerIcon(EditorUI* ui, int objectID, float size) {
        if (auto btn = ui->getCreateBtn(objectID, 4)) {
            if (auto img = btn->getNormalImage()) {
                img->removeFromParentAndCleanup(false);
                float h = img->getContentSize().height;
                if (h > 0.f) img->setScale(size / h);
                return img;
            }
        }
        if (auto frame = ObjectToolbox::sharedState()->intKeyToFrame(objectID)) {
            if (auto spr = CCSprite::createWithSpriteFrameName(frame)) {
                float w = spr->getContentSize().width;
                float h = spr->getContentSize().height;
                if (w > 0.f && h > 0.f) spr->setScale(std::min(size / w, size / h));
                return spr;
            }
        }
        return nullptr;
    }

    std::string s_lastQuery;
    std::optional<float> s_lastScrollY;
}

// Menu que solo recibe toques dentro del area visible de la lista.
// Sin esto, las filas que quedan fuera de la zona visible (por scroll) siguen
// siendo "clicables" aunque no se vean, y roban los clics de otros botones.
class ClippedMenu : public CCMenu {
public:
    ScrollLayer* m_clip = nullptr;

    static ClippedMenu* create(ScrollLayer* clip) {
        auto ret = new ClippedMenu();
        if (ret->init()) {
            ret->m_clip = clip;
            ret->autorelease();
            return ret;
        }
        delete ret;
        return nullptr;
    }

    bool ccTouchBegan(CCTouch* touch, CCEvent* event) override {
        if (m_clip) {
            auto local = m_clip->convertToNodeSpace(touch->getLocation());
            auto size = m_clip->getContentSize();
            if (local.x < 0.f || local.y < 0.f || local.x > size.width || local.y > size.height) {
                return false;
            }
        }
        return CCMenu::ccTouchBegan(touch, event);
    }
};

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
    std::vector<Ref<GameObject>> m_hits;

    struct Entry {
        Ref<GameObject> obj;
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
            this->search(text, false);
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

        // recuperar la ultima busqueda y la posicion del scroll
        if (!s_lastQuery.empty()) m_input->setString(s_lastQuery);
        this->search(s_lastQuery, true);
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
    static Entry makeEntry(GameObject* obj) {
        Entry e{Ref<GameObject>(obj), 0, 'G'};
        auto eo = typeinfo_cast<EffectGameObject*>(obj);
        switch (obj->m_objectID) {
            case 1611:  // Count
            case 1811:  // Instant Count
                if (eo) e.number = eo->m_itemID;
                e.kind = 'I';
                break;
            case 899:   // Color
                e.number = obj->m_targetColor;
                e.kind = 'C';
                break;
            default:
                if (eo) e.number = eo->m_targetGroupID;
                break;
        }
        return e;
    }

    void search(std::string const& query, bool restoreScroll) {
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
            if (!obj || !isTriggerObject(obj)) continue;

            auto entry = makeEntry(obj);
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

        auto menu = ClippedMenu::create(m_list);
        menu->setPosition({0.f, 0.f});
        menu->setContentSize({LIST_W, contentH});
        content->addChild(menu);

        for (size_t i = 0; i < shown; i++) {
            auto& entry = entries[i];
            auto obj = entry.obj.data();
            m_hits.push_back(entry.obj);

            auto node = CCNode::create();
            node->setContentSize({ROW_W, ROW_H});

            auto rowBg = CCScale9Sprite::create("square02b_001.png", {0, 0, 80, 80});
            rowBg->setColor({100, 56, 33});
            rowBg->setContentSize({ROW_W, ROW_H});
            rowBg->setPosition({ROW_W / 2.f, ROW_H / 2.f});
            node->addChild(rowBg);

            // icono del trigger
            if (auto icon = makeTriggerIcon(m_ui, obj->m_objectID, 26.f)) {
                icon->setAnchorPoint({.5f, .5f});
                icon->setPosition({18.f, ROW_H / 2.f});
                node->addChild(icon);
            }

            // nombre
            auto name = CCLabelBMFont::create(triggerName(obj->m_objectID).c_str(), "bigFont.fnt");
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
            auto detail = triggerDetail(obj);
            auto pos = CCLabelBMFont::create(
                fmt::format("X {}  Y {}", static_cast<int>(obj->getPositionX()),
                    static_cast<int>(obj->getPositionY())).c_str(), "bigFont.fnt");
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

        if (restoreScroll && s_lastScrollY) {
            // volver a donde estaba la lista la ultima vez
            float minY = std::min(0.f, LIST_H - contentH);   // arriba del todo
            content->setPositionY(std::clamp(*s_lastScrollY, minY, 0.f));
        } else {
            m_list->scrollToTop();
        }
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

    // guardar la posicion de la lista al cerrar (por boton, tecla atras o al ir a un trigger)
    void onClose(CCObject* sender) override {
        if (m_list) s_lastScrollY = m_list->m_contentLayer->getPositionY();
        Popup::onClose(sender);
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
