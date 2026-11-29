#include <Geode/Geode.hpp>
#include <Geode/modify/GJBaseGameLayer.hpp>
#include <Geode/modify/PlayLayer.hpp>
#include <Geode/modify/PlayerObject.hpp>
#include <Geode/modify/PauseLayer.hpp>
#include "ModState.hpp"
#include "BotMechanics.hpp"
#include "RenderEngine.hpp"
#include "ModMenuPopup.hpp"

using namespace geode::prelude;

class $modify(BotBaseGameLayer, GJBaseGameLayer) {
    void update(float dt) {
        auto& state = ModState::get();
        double fixedStep = 1.0 / static_cast<double>(state.tps);
        state.accumulator += static_cast<double>(dt);

        int maxSubsteps = 16;
        int steps = 0;

        while (state.accumulator >= fixedStep && steps < maxSubsteps) {
            state.accumulator -= fixedStep;
            state.currentTick++;
            steps++;

            GJBaseGameLayer::update(static_cast<float>(fixedStep));

            BotMechanics::processMacroTick(this, m_player1, m_player2, state.currentTick);
            BotMechanics::tickAutoClicker(this, m_player1);
            BotMechanics::tickSwiftClicksWave(this, m_player1);
            BotMechanics::tickAutoUfoStraightFly(this, m_player1, false);
            BotMechanics::tickAutoShipStraightFly(this, m_player1);
            BotMechanics::syncHitboxes(this, m_player1, m_player2);

            RenderEngine::get().onSimulationStep(this, fixedStep);
        }
    }
};

class $modify(BotPlayLayer, PlayLayer) {
    void resetLevel() {
        PlayLayer::resetLevel();
        ModState::get().resetAttemptCounters();
    }

    void destroyPlayer(PlayerObject* player, GameObject* object) {
        auto& state = ModState::get();
        if (state.noclipEnabled) {
            bool isP2 = (player == m_player2);
            if (state.noclipTarget == NoclipTarget::Both) {
                return;
            }
            if (state.noclipTarget == NoclipTarget::Player1 && !isP2) {
                return;
            }
            if (state.noclipTarget == NoclipTarget::Player2 && isP2) {
                return;
            }
        }
        PlayLayer::destroyPlayer(player, object);
    }
};

class $modify(BotPlayerObject, PlayerObject) {
    bool pushButton(PlayerButton btn) {
        bool res = PlayerObject::pushButton(btn);
        auto& state = ModState::get();
        BotMechanics::applyVelocityUnrounding(this);
        BotMechanics::recordButtonEvent(state.currentTick, true, false, static_cast<int>(btn), this);
        return res;
    }

    void releaseButton(PlayerButton btn) {
        PlayerObject::releaseButton(btn);
        auto& state = ModState::get();
        BotMechanics::recordButtonEvent(state.currentTick, false, false, static_cast<int>(btn), this);
    }
};

class $modify(BotPauseLayer, PauseLayer) {
    void customSetup() {
        PauseLayer::customSetup();
        auto menu = this->getChildByID("left-button-menu");
        if (!menu) {
            menu = CCMenu::create();
            menu->setPosition({ 70.f, 70.f });
            this->addChild(menu);
        }

        auto spr = ButtonSprite::create("Mod Menu", "goldFont.fnt", "GJ_button_01.png", .65f);
        auto btn = CCMenuItemSpriteExtra::create(
            spr, this,
            menu_selector(BotPauseLayer::onOpenModMenu)
        );
        menu->addChild(btn);
    }

    void onOpenModMenu(CCObject*) {
        if (auto popup = ModMenuPopup::create()) {
            popup->show();
        }
    }
};