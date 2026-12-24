#include <Geode/Geode.hpp>
#include <Geode/modify/MenuLayer.hpp>
#include <Geode/modify/PlayLayer.hpp>
#include <Geode/ui/Popup.hpp>
#include <Geode/ui/GeodeUI.hpp>
#include <Geode/ui/Notification.hpp>
#include <cmath>
#include <chrono>
#include <random>
#include <thread>

using namespace geode::prelude;

enum class Fx {
    Lag, Invertido, Espejo, Zoom, Mini, Terremoto, Borracho, Oscuridad,
    Anuncio, Invisible, Turbo, Lento, Distorsion, Ardilla, Demonio, Explosiones, Mudo
};

static std::mt19937 rng{std::random_device{}()};
static float azar(float a, float b) {
    return std::uniform_real_distribution<float>(a, b)(rng);
}

class Sufrimiento : public CCNode {
    PlayLayer* m_play = nullptr;
    CCNode* m_extra = nullptr;
    FMOD::DSP* m_dsp = nullptr;
    Fx m_fx = Fx::Lag;
    bool m_activo = false;
    float m_tiempo = 0.f;
    float m_reloj = 0.f;
    float m_volumen = 1.f;

    static FMOD::ChannelGroup* master() {
        FMOD::ChannelGroup* g = nullptr;
        FMODAudioEngine::sharedEngine()->m_system->getMasterChannelGroup(&g);
        return g;
    }

public:
    static Sufrimiento* create(PlayLayer* play) {
        auto ret = new Sufrimiento();
        if (ret->init()) {
            ret->m_play = play;
            ret->autorelease();
            ret->scheduleUpdate();
            return ret;
        }
        delete ret;
        return nullptr;
    }

    void limpiar() {
        if (!m_activo) return;
        m_activo = false;
        m_play->setRotation(0.f);
        m_play->setScale(1.f);
        m_play->setPosition({0.f, 0.f});
        CCDirector::get()->getScheduler()->setTimeScale(1.f);
        if (auto g = master()) {
            g->setPitch(1.f);
            if (m_fx == Fx::Mudo) g->setVolume(m_volumen);
            if (m_dsp) g->removeDSP(m_dsp);
        }
        if (m_dsp) {
            m_dsp->release();
            m_dsp = nullptr;
        }
        if (m_fx == Fx::Invisible) {
            if (m_play->m_player1) m_play->m_player1->setVisible(true);
            if (m_play->m_player2) m_play->m_player2->setVisible(true);
        }
        if (m_extra) {
            m_extra->removeFromParent();
            m_extra = nullptr;
        }
    }

    void onExit() override {
        limpiar();
        CCNode::onExit();
    }

    void aviso(char const* texto) {
        Notification::create(texto, NotificationIcon::Warning, 2.f)->show();
    }

    void activar() {
        auto mod = Mod::get();
        std::vector<Fx> lista;
        auto meter = [&](char const* key, std::initializer_list<Fx> fx) {
            if (mod->getSettingValue<bool>(key)) lista.insert(lista.end(), fx);
        };
        meter("visuales", {Fx::Invertido, Fx::Espejo, Fx::Zoom, Fx::Mini, Fx::Terremoto,
                           Fx::Borracho, Fx::Oscuridad, Fx::Anuncio, Fx::Invisible});
        meter("audio", {Fx::Distorsion, Fx::Ardilla, Fx::Demonio, Fx::Explosiones, Fx::Mudo});
        meter("lag", {Fx::Lag});
        meter("velocidad", {Fx::Turbo, Fx::Lento});
        if (lista.empty()) return;

        std::uniform_int_distribution<size_t> pick(0, lista.size() - 1);
        m_fx = lista[pick(rng)];
        m_activo = true;
        auto win = CCDirector::get()->getWinSize();
        auto sch = CCDirector::get()->getScheduler();

        switch (m_fx) {
            case Fx::Lag: aviso("10 FPS de los pobres"); break;
            case Fx::Invertido: m_play->setRotation(180.f); aviso("De cabeza"); break;
            case Fx::Espejo: m_play->setScaleX(-1.f); aviso("Modo espejo"); break;
            case Fx::Zoom: m_play->setScale(1.7f); aviso("Zoom en tu cara"); break;
            case Fx::Mini: m_play->setScale(0.4f); aviso("Pantalla de Nokia"); break;
            case Fx::Terremoto: aviso("Terremoto"); break;
            case Fx::Borracho: aviso("Andas pedo"); break;
            case Fx::Oscuridad:
                m_extra = CCLayerColor::create({0, 0, 0, 230});
                this->addChild(m_extra);
                aviso("Se fue la luz");
                break;
            case Fx::Anuncio: {
                auto caja = CCLayerColor::create({255, 0, 200, 255}, win.width * .5f, win.height * .6f);
                caja->setPosition({azar(0.f, win.width * .5f), azar(0.f, win.height * .4f)});
                auto txt = CCLabelBMFont::create("COMPRA\nROBUX", "bigFont.fnt");
                txt->setPosition(caja->getContentSize() / 2);
                txt->setScale(.7f);
                caja->addChild(txt);
                m_extra = caja;
                this->addChild(m_extra);
                break;
            }
            case Fx::Invisible: aviso("Y tu icono?"); break;
            case Fx::Turbo: sch->setTimeScale(1.5f); aviso("Turbo"); break;
            case Fx::Lento: sch->setTimeScale(.5f); aviso("Camara lenta"); break;
            case Fx::Distorsion: {
                auto sys = FMODAudioEngine::sharedEngine()->m_system;
                sys->createDSPByType(FMOD_DSP_TYPE_DISTORTION, &m_dsp);
                if (m_dsp) {
                    m_dsp->setParameterFloat(FMOD_DSP_DISTORTION_LEVEL, .9f);
                    master()->addDSP(0, m_dsp);
                }
                aviso("Bocina reventada");
                break;
            }
            case Fx::Ardilla: master()->setPitch(1.6f); aviso("Ardillitas"); break;
            case Fx::Demonio: master()->setPitch(.6f); aviso("Voz del diablo"); break;
            case Fx::Explosiones: aviso("Boom boom"); break;
            case Fx::Mudo:
                master()->getVolume(&m_volumen);
                master()->setVolume(0.f);
                aviso("Silencio incomodo");
                break;
        }
    }

    void update(float dt) override {
        float escala = CCDirector::get()->getScheduler()->getTimeScale();
        float real = escala > 0.f ? dt / escala : dt;
        m_tiempo += real;
        m_reloj += real;

        if (m_tiempo >= Mod::get()->getSettingValue<int64_t>("intervalo")) {
            m_tiempo = 0.f;
            limpiar();
            activar();
        }
        if (!m_activo) return;

        switch (m_fx) {
            case Fx::Lag:
                std::this_thread::sleep_for(std::chrono::milliseconds(90));
                break;
            case Fx::Terremoto:
                m_play->setPosition({azar(-8.f, 8.f), azar(-8.f, 8.f)});
                break;
            case Fx::Borracho:
                m_play->setRotation(std::sin(m_reloj * 3.f) * 20.f);
                break;
            case Fx::Invisible:
                if (m_play->m_player1) m_play->m_player1->setVisible(false);
                if (m_play->m_player2) m_play->m_player2->setVisible(false);
                break;
            case Fx::Explosiones:
                if (azar(0.f, 1.f) < real * 5.f) {
                    FMODAudioEngine::sharedEngine()->playEffect("explode_11.ogg");
                }
                break;
            default: break;
        }
    }
};

class $modify(SufrirPlayLayer, PlayLayer) {
    struct Fields {
        Sufrimiento* nodo = nullptr;
    };

    bool init(GJGameLevel* level, bool useReplay, bool dontCreateObjects) {
        if (!PlayLayer::init(level, useReplay, dontCreateObjects)) return false;
        if (Mod::get()->getSavedValue<bool>("activo", false)) {
            m_fields->nodo = Sufrimiento::create(this);
            this->addChild(m_fields->nodo, 1000);
        }
        return true;
    }

    void pauseGame(bool unfocused) {
        if (m_fields->nodo) m_fields->nodo->limpiar();
        PlayLayer::pauseGame(unfocused);
    }

    void levelComplete() {
        if (m_fields->nodo) {
            m_fields->nodo->limpiar();
            m_fields->nodo->unscheduleUpdate();
        }
        PlayLayer::levelComplete();
    }
};

class SufrirPopup : public geode::Popup {
    bool init() {
        if (!Popup::init(280.f, 180.f)) return false;
        this->setTitle("Modo Sufrimiento");

        auto toggle = CCMenuItemToggler::createWithStandardSprites(
            this, menu_selector(SufrirPopup::onToggle), .9f);
        toggle->toggle(Mod::get()->getSavedValue<bool>("activo", false));
        m_buttonMenu->addChildAtPosition(toggle, Anchor::Center, {-60.f, 10.f});

        auto label = CCLabelBMFont::create("Activar", "bigFont.fnt");
        label->setScale(.6f);
        m_mainLayer->addChildAtPosition(label, Anchor::Center, {20.f, 10.f});

        auto config = CCMenuItemSpriteExtra::create(
            ButtonSprite::create("Opciones"), this, menu_selector(SufrirPopup::onConfig));
        m_buttonMenu->addChildAtPosition(config, Anchor::Bottom, {0.f, 35.f});
        return true;
    }

    void onToggle(CCObject* sender) {
        auto t = static_cast<CCMenuItemToggler*>(sender);
        Mod::get()->setSavedValue<bool>("activo", !t->isToggled());
    }

    void onConfig(CCObject*) {
        openSettingsPopup(Mod::get());
    }

public:
    static SufrirPopup* create() {
        auto ret = new SufrirPopup();
        if (ret->init()) {
            ret->autorelease();
            return ret;
        }
        delete ret;
        return nullptr;
    }
};

class $modify(SufrirMenuLayer, MenuLayer) {
    bool init() {
        if (!MenuLayer::init()) return false;
        auto menu = this->getChildByID("bottom-menu");
        if (!menu) return true;
        auto btn = CCMenuItemSpriteExtra::create(
            CircleButtonSprite::createWithSpriteFrameName("diffIcon_06_btn_001.png"),
            this, menu_selector(SufrirMenuLayer::onSufrir));
        btn->setID("sufrir-button"_spr);
        menu->addChild(btn);
        menu->updateLayout();
        return true;
    }

    void onSufrir(CCObject*) {
        SufrirPopup::create()->show();
    }
};
