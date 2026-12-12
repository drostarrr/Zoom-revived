// Zoom Revived - zoom and pan around the level while the game is paused.
//
// How it works: while paused, GD's scene holds the PlayLayer (the level) and the
// PauseLayer (the menu) side by side. We scale and move the PlayLayer, and hide the
// PauseLayer when you want a clear view. Everything is undone when the pause menu
// closes, however it closes (resume, restart, practice, quit).

#include <Geode/Geode.hpp>
#include <Geode/utils/Keyboard.hpp>

#include <algorithm>
#include <cmath>

using namespace geode::prelude;

namespace {
    constexpr float ZOOM_EPSILON = 0.0005f;

    template <class T>
    T setting(char const* key) {
        return Mod::get()->getSettingValue<T>(key);
    }

    PauseLayer* findPauseLayer() {
        auto scene = CCScene::get();
        return scene ? scene->getChildByType<PauseLayer>(0) : nullptr;
    }

    // True if a popup (settings, quit confirmation, another mod's menu...) is open on top
    // of the pause menu - we must not zoom or pan behind it.
    bool popupOpenAbove(CCNode* pause) {
        auto scene = CCScene::get();
        if (!scene || !pause || !scene->getChildren()) return false;
        for (auto child : CCArrayExt<CCNode*>(scene->getChildren())) {
            if (child == pause || !child->isVisible()) continue;
            if (child->getZOrder() >= pause->getZOrder() && typeinfo_cast<FLAlertLayer*>(child)) {
                return true;
            }
        }
        return false;
    }

    std::string toggleKeyName() {
        auto binds = setting<std::vector<Keybind>>("toggle-menu");
        return binds.empty() ? std::string() : binds.front().toString();
    }
}

class ZoomController : public CCNode {
public:
    static ZoomController* create() {
        auto ret = new ZoomController();
        if (ret->init()) {
            ret->autorelease();
            return ret;
        }
        delete ret;
        return nullptr;
    }

    bool init() override {
        if (!CCNode::init()) return false;
        this->setID("zoom-controller"_spr);
        this->scheduleUpdate();
        return true;
    }

    void onExit() override {
        s_dragging = false;
        this->restorePlayLayer();
        if (m_hint) {
            m_hint->removeFromParent();
            m_hint = nullptr;
        }
        CCNode::onExit();
    }

    void update(float dt) override {
        if (std::abs(m_zoom - m_targetZoom) <= ZOOM_EPSILON) return;

        float next = m_targetZoom;
        if (setting<bool>("smooth-zoom")) {
            next = m_zoom + (m_targetZoom - m_zoom) * (1.f - std::exp(-dt * 18.f));
            if (std::abs(next - m_targetZoom) <= ZOOM_EPSILON) next = m_targetZoom;
        }
        this->applyZoom(next, m_focus);

        if (m_zoom == 1.f && setting<bool>("auto-show-menu")) {
            this->setMenuVisible(true);
        }
    }

    // Set while any drag is in progress, so mouse movement can be ignored instantly otherwise
    static inline bool s_dragging = false;

    void toggleMenu() {
        if (auto pause = this->getParent()) {
            this->setMenuVisible(!pause->isVisible());
        }
    }

private:
    float m_zoom = 1.f;        // current zoom (1 = normal)
    float m_targetZoom = 1.f;  // where smooth zoom is heading
    CCPoint m_focus;           // screen point the zoom is centred on (the cursor)

    bool m_saved = false;
    CCPoint m_origPos;
    float m_origScale = 1.f;

    bool m_dragging = false;
    bool m_leftDrag = false;
    CCPoint m_lastMouse;

    CCLabelBMFont* m_hint = nullptr;

    PlayLayer* playLayer() {
        auto play = PlayLayer::get();
        if (play && !m_saved) {
            m_origPos = play->getPosition();
            m_origScale = play->getScale();
            m_saved = true;
        }
        return play;
    }

    bool menuVisible() {
        auto pause = this->getParent();
        return pause && pause->isVisible();
    }

    void setMenuVisible(bool visible) {
        auto pause = this->getParent();
        if (!pause || pause->isVisible() == visible) return;
        pause->setVisible(visible);
        this->updateHint();
    }

    // Small reminder of the controls while the menu is hidden
    void updateHint() {
        bool show = !this->menuVisible() && setting<bool>("show-hint");
        if (show && !m_hint) {
            auto scene = CCScene::get();
            if (!scene) return;
            auto key = toggleKeyName();
            std::string text = "Scroll: zoom   Middle-click drag: move";
            if (!key.empty()) text += "   " + key + ": show menu";
            m_hint = CCLabelBMFont::create(text.c_str(), "chatFont.fnt");
            m_hint->setScale(.55f);
            m_hint->setOpacity(150);
            m_hint->setAnchorPoint({.5f, 0.f});
            m_hint->setPosition({CCDirector::get()->getWinSize().width / 2.f, 4.f});
            m_hint->setID("controls-hint"_spr);
            scene->addChild(m_hint, 1000);
        }
        else if (!show && m_hint) {
            m_hint->removeFromParent();
            m_hint = nullptr;
        }
    }

    // Scale the level so that the point under `focus` stays under `focus`.
    void applyZoom(float zoom, CCPoint focus) {
        auto play = this->playLayer();
        if (!play) return;
        auto local = play->convertToNodeSpace(focus);
        play->setScale(m_origScale * zoom);
        auto moved = play->convertToWorldSpace(local);
        play->setPosition(play->getPosition() + (focus - moved));
        m_zoom = zoom;
        this->clampPosition();
    }

    // Never let the edge of the level come into view.
    void clampPosition() {
        auto play = this->playLayer();
        if (!play) return;
        if (m_zoom <= 1.f + ZOOM_EPSILON) {
            play->setScale(m_origScale);
            play->setPosition(m_origPos);
            m_zoom = 1.f;
            return;
        }
        auto win = CCDirector::get()->getWinSize();
        auto box = play->boundingBox();
        CCPoint shift = {0.f, 0.f};
        if (box.getMinX() > 0.f) shift.x = -box.getMinX();
        else if (box.getMaxX() < win.width) shift.x = win.width - box.getMaxX();
        if (box.getMinY() > 0.f) shift.y = -box.getMinY();
        else if (box.getMaxY() < win.height) shift.y = win.height - box.getMaxY();
        play->setPosition(play->getPosition() + shift);
    }

    void restorePlayLayer() {
        if (!m_saved) return;
        if (auto play = PlayLayer::get()) {
            play->setScale(m_origScale);
            play->setPosition(m_origPos);
        }
        m_zoom = m_targetZoom = 1.f;
    }

public:
    bool inputBlocked() {
        return popupOpenAbove(this->getParent());
    }

    bool onScroll(double x, double y) {
        // Ignore sideways scrolling (tilting the wheel), which GD would otherwise treat as "up"
        if (y == 0.0 || std::abs(x) > std::abs(y)) return false;
        if (setting<bool>("alt-disables-zoom") && CCKeyboardDispatcher::get()->getAltKeyPressed()) return false;
        if (this->inputBlocked() || !PlayLayer::get()) return false;

        if (setting<bool>("invert-scroll")) y = -y;
        float step = static_cast<float>(setting<double>("zoom-speed")) * 0.15f;
        float maxZoom = static_cast<float>(setting<double>("max-zoom"));
        float newTarget = std::clamp(m_targetZoom * std::exp(static_cast<float>(y) * step), 1.f, maxZoom);

        if (m_targetZoom <= 1.f + ZOOM_EPSILON && newTarget > 1.f + ZOOM_EPSILON && setting<bool>("auto-hide-menu")) {
            this->setMenuVisible(false);
        }
        m_targetZoom = newTarget;
        m_focus = getMousePos();
        if (!setting<bool>("smooth-zoom")) {
            this->update(0.f);
        }
        return true; // don't let GD also handle this scroll
    }

    bool onMouseButton(MouseInputData& data) {
        using Action = MouseInputData::Action;
        using Button = MouseInputData::Button;
        bool press = data.action == Action::Press;

        if (data.button == Button::Middle) {
            if (press) {
                if (this->inputBlocked()) return false;
                m_dragging = s_dragging = true;
                m_leftDrag = false;
                m_lastMouse = getMousePos();
                return true;
            }
            bool was = m_dragging && !m_leftDrag;
            if (was) m_dragging = s_dragging = false;
            return was;
        }

        if (data.button == Button::Left) {
            if (press) {
                // Left-drag only when the menu is hidden, so menu buttons keep working
                if (!setting<bool>("left-drag-pan") || this->menuVisible() || m_zoom <= 1.f || this->inputBlocked()) {
                    return false;
                }
                m_dragging = s_dragging = true;
                m_leftDrag = true;
                m_lastMouse = getMousePos();
                return true;
            }
            if (m_leftDrag) {
                m_leftDrag = false;
                m_dragging = s_dragging = false;
                return true;
            }
        }
        return false;
    }

    bool onMouseMove() {
        if (!m_dragging) {
            s_dragging = false;
            return false;
        }
        auto pos = getMousePos();
        auto delta = pos - m_lastMouse;
        m_lastMouse = pos;
        if (m_zoom > 1.f) {
            if (auto play = this->playLayer()) {
                play->setPosition(play->getPosition() + delta);
                this->clampPosition();
            }
        }
        return true;
    }
};

// The controller is only created the first time you actually use zoom while paused,
// so opening the pause menu costs nothing extra.
static ZoomController* getController(bool create) {
    auto pause = findPauseLayer();
    if (!pause || !PlayLayer::get()) return nullptr;
    auto controller = pause->getChildByType<ZoomController>(0);
    if (!controller && create) {
        controller = ZoomController::create();
        pause->addChild(controller);
    }
    return controller;
}

$on_mod(Loaded) {
    ScrollWheelEvent().listen([](double x, double y) {
        auto controller = getController(true);
        return controller ? controller->onScroll(x, y) : false;
    }).leak();

    MouseInputEvent().listen([](MouseInputData& data) {
        using Button = MouseInputData::Button;
        if (data.button != Button::Middle && data.button != Button::Left) return false;
        // Middle-click can start a drag on its own; left-click only matters once zoom is in use
        bool create = data.button == Button::Middle && data.action == MouseInputData::Action::Press;
        auto controller = getController(create);
        return controller ? controller->onMouseButton(data) : false;
    }).leak();

    MouseMoveEvent().listen([](int32_t, int32_t) {
        if (!ZoomController::s_dragging) return false;
        auto controller = getController(false);
        return controller ? controller->onMouseMove() : false;
    }).leak();

    listenForKeybindSettingPresses("toggle-menu", [](Keybind const&, bool down, bool repeat, double) {
        if (!down || repeat) return;
        if (auto controller = getController(true)) {
            controller->toggleMenu();
        }
    });
}
