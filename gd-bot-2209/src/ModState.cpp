#include "ModState.hpp"
#include <cstdio>

using namespace geode::prelude;

ModState& ModState::get() {
    static ModState instance;
    return instance;
}

void ModState::setPhysics21(bool enabled) {
    physics21 = enabled;
    if (physics21) {
        velocityUnrounding = true;
        applyTpsInput(tps);
    }
}

void ModState::applyTpsInput(float newTps) {
    if (updatingTpsFrom21) {
        return;
    }
    if (newTps < 20.f) {
        newTps = 20.f;
    }
    if (newTps > 20000.f) {
        newTps = 20000.f;
    }

    if (physics21) {
        updatingTpsFrom21 = true;
        tps = newTps * 4.f;
        updatingTpsFrom21 = false;
    } else {
        tps = newTps;
    }
}

std::string ModState::formatPosition5(float x, float y) const {
    char buf[128];
    std::snprintf(buf, sizeof(buf), "%.5f, %.5f", static_cast<double>(x), static_cast<double>(y));
    return std::string(buf);
}

void ModState::copyPositionToClipboard(float x, float y) const {
    clipboard::write(formatPosition5(x, y));
}

void ModState::resetAttemptCounters() {
    currentTick = 0;
    accumulator = 0.0;
    playbackIndex = 0;
    clickFrameCounter = 0;
    clickHoldPhase = true;
    dashOrbCount = 0;
    pendingSwiftClicks = 0;
    shipMicroHolding = false;
}