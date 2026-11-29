#pragma once
#include <Geode/Geode.hpp>
#include "ModState.hpp"

class BotMechanics {
public:
    static PlayerPhysicsSnapshot capturePlayerPhysics(PlayerObject* player, uint32_t tick);
    static void applyPlayerPhysics(PlayerObject* player, const PlayerPhysicsSnapshot& snap);
    static void applyVelocityUnrounding(PlayerObject* player);
    static void syncHitboxes(GJBaseGameLayer* gameLayer, PlayerObject* p1, PlayerObject* p2);

    static void tickAutoClicker(GJBaseGameLayer* gameLayer, PlayerObject* p1);
    static void onDashOrbTriggered(GJBaseGameLayer* gameLayer, PlayerObject* player);
    static void tickSwiftClicksWave(GJBaseGameLayer* gameLayer, PlayerObject* player);

    static void tickAutoUfoStraightFly(GJBaseGameLayer* gameLayer, PlayerObject* player, bool blackOrbActive);
    static void tickAutoShipStraightFly(GJBaseGameLayer* gameLayer, PlayerObject* player);

    static void processMacroTick(GJBaseGameLayer* gameLayer, PlayerObject* p1, PlayerObject* p2, uint32_t tick);
    static void recordButtonEvent(uint32_t tick, bool isPush, bool isPlayer2, int button, PlayerObject* player);
};