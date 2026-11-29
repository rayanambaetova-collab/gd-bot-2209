#include "BotMechanics.hpp"
#include <cmath>
#include <algorithm>

using namespace geode::prelude;

PlayerPhysicsSnapshot BotMechanics::capturePlayerPhysics(PlayerObject* player, uint32_t tick) {
    PlayerPhysicsSnapshot snap;
    if (!player) return snap;

    snap.tick = tick;
    auto pos = player->getPosition();
    snap.x = pos.x;
    snap.y = pos.y;
    snap.xVel = player->m_playerSpeed;
    snap.yVel = player->m_yVelocity;
    snap.yAccel = player->m_yAccel;
    snap.onGround = player->m_isOnGround;
    snap.isHolding = player->m_isHolding;
    snap.isShip = player->m_isShip;
    snap.isBird = player->m_isBird;
    snap.isDart = player->m_isDart;
    snap.isRobot = player->m_isRobot;
    snap.isSpider = player->m_isSpider;
    snap.isMini = (player->m_vehicleSize < 0.99f);
    snap.isUpsideDown = player->m_isUpsideDown;
    return snap;
}

void BotMechanics::applyPlayerPhysics(PlayerObject* player, const PlayerPhysicsSnapshot& snap) {
    if (!player) return;

    player->setPosition({ snap.x, snap.y });
    player->m_playerSpeed = static_cast<float>(snap.xVel);
    player->m_yVelocity = snap.yVel;
    player->m_yAccel = snap.yAccel;
    player->m_isOnGround = snap.onGround;
    player->m_isHolding = snap.isHolding;
    player->m_isUpsideDown = snap.isUpsideDown;
}

void BotMechanics::applyVelocityUnrounding(PlayerObject* player) {
    if (!player) return;
    auto& state = ModState::get();
    if (!state.velocityUnrounding && !state.physics21) return;

    double ratio = 240.0 / static_cast<double>(state.tps);
    if (std::abs(ratio - 1.0) > 1e-6) {
        player->m_yVelocity = player->m_yVelocity * ratio;
    }
}

void BotMechanics::syncHitboxes(GJBaseGameLayer* gameLayer, PlayerObject* p1, PlayerObject* p2) {
    auto& state = ModState::get();
    if (!state.syncHitboxes || !gameLayer) return;

    if (p1) {
        p1->updateShipRotation(0.f);
    }
    if (p2) {
        p2->updateShipRotation(0.f);
    }
}

void BotMechanics::tickAutoClicker(GJBaseGameLayer* gameLayer, PlayerObject* p1) {
    auto& state = ModState::get();
    if (!state.autoClickerEnabled || !gameLayer || !p1) return;

    int holdLimit = std::max(1, state.holdFrames);
    int relLimit = std::max(1, state.releaseFrames);

    state.clickFrameCounter++;

    if (state.clickHoldPhase) {
        if (state.clickFrameCounter == 1) {
            gameLayer->handleButton(true, 1, true);
        }
        if (state.clickFrameCounter >= holdLimit) {
            state.clickFrameCounter = 0;
            state.clickHoldPhase = false;
            gameLayer->handleButton(false, 1, true);
        }
    } else {
        if (state.clickFrameCounter >= relLimit) {
            state.clickFrameCounter = 0;
            state.clickHoldPhase = true;
            gameLayer->handleButton(true, 1, true);
        }
    }
}

void BotMechanics::onDashOrbTriggered(GJBaseGameLayer* gameLayer, PlayerObject* player) {
    auto& state = ModState::get();
    if (!state.swiftClicksEnabled || !gameLayer || !player) return;

    state.dashOrbCount++;
    if (player->m_isDart) {
        state.pendingSwiftClicks += 2;
    }
}

void BotMechanics::tickSwiftClicksWave(GJBaseGameLayer* gameLayer, PlayerObject* player) {
    auto& state = ModState::get();
    if (!state.swiftClicksEnabled || !gameLayer || !player) return;

    if (!player->m_isDart) {
        state.pendingSwiftClicks = 0;
        return;
    }

    if (state.pendingSwiftClicks > 0) {
        bool pushState = (state.currentTick % 2 == 0);
        gameLayer->handleButton(pushState, 1, true);
        if (!pushState) {
            state.pendingSwiftClicks--;
        }
    }
}

void BotMechanics::tickAutoUfoStraightFly(GJBaseGameLayer* gameLayer, PlayerObject* player, bool blackOrbActive) {
    auto& state = ModState::get();
    if (!state.autoUfoStraightFly || !gameLayer || !player) return;
    if (!player->m_isBird) return;

    float currentY = player->getPositionY();
    double velY = player->m_yVelocity;
    float tpsScale = state.tps / 240.f;
    float tolerance = 2.0f / std::max(0.25f, tpsScale);

    if (blackOrbActive || (currentY < state.ufoTargetY - tolerance && velY < 1.5)) {
        gameLayer->handleButton(true, 1, true);
        gameLayer->handleButton(false, 1, true);
    }
}

void BotMechanics::tickAutoShipStraightFly(GJBaseGameLayer* gameLayer, PlayerObject* player) {
    auto& state = ModState::get();
    if (!state.autoShipStraightFly || !gameLayer || !player) return;
    if (!player->m_isShip) return;

    static float anchorY = 0.f;
    static bool hasAnchor = false;
    if (!hasAnchor) {
        anchorY = player->getPositionY();
        hasAnchor = true;
    }

    float diffY = player->getPositionY() - anchorY;
    double velY = player->m_yVelocity;
    double tpsFactor = 240.0 / static_cast<double>(state.tps);

    bool shouldHold = (diffY < -0.35f) || (diffY <= 0.35f && velY * tpsFactor < -0.4);

    if (shouldHold != state.shipMicroHolding) {
        state.shipMicroHolding = shouldHold;
        gameLayer->handleButton(shouldHold, 1, true);
    }
}

void BotMechanics::processMacroTick(GJBaseGameLayer* gameLayer, PlayerObject* p1, PlayerObject* p2, uint32_t tick) {
    auto& state = ModState::get();
    if (state.botMode != BotMode::Playback || !gameLayer) return;

    while (state.playbackIndex < state.macroEvents.size() &&
           state.macroEvents[state.playbackIndex].tick <= tick) {
        const auto& ev = state.macroEvents[state.playbackIndex];
        gameLayer->handleButton(ev.isPush, ev.button, !ev.isPlayer2);
        if (ev.isPlayer2 && p2) {
            applyPlayerPhysics(p2, ev.snapshot);
        } else if (p1) {
            applyPlayerPhysics(p1, ev.snapshot);
        }
        state.playbackIndex++;
    }
}

void BotMechanics::recordButtonEvent(uint32_t tick, bool isPush, bool isPlayer2, int button, PlayerObject* player) {
    auto& state = ModState::get();
    if (state.botMode != BotMode::Record) return;

    MacroEvent ev;
    ev.tick = tick;
    ev.isPush = isPush;
    ev.isPlayer2 = isPlayer2;
    ev.button = button;
    ev.snapshot = capturePlayerPhysics(player, tick);
    state.macroEvents.push_back(ev);
}