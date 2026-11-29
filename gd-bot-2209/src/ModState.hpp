#pragma once
#include <Geode/Geode.hpp>
#include <vector>
#include <string>
#include <cstdint>

enum class NoclipTarget {
    None = 0,
    Player1,
    Player2,
    Both
};

enum class BotMode {
    Off = 0,
    Record,
    Playback
};

enum class MenuTab {
    PhysicsTPS = 0,
    BotClicks,
    StraightFly,
    NoclipRender
};

struct PlayerPhysicsSnapshot {
    uint32_t tick = 0;
    float x = 0.f;
    float y = 0.f;
    double xVel = 0.0;
    double yVel = 0.0;
    double yAccel = 0.0;
    bool onGround = false;
    bool isHolding = false;
    bool isShip = false;
    bool isBird = false;
    bool isDart = false;
    bool isRobot = false;
    bool isSpider = false;
    bool isMini = false;
    bool isUpsideDown = false;
};

struct MacroEvent {
    uint32_t tick = 0;
    bool isPush = true;
    bool isPlayer2 = false;
    int button = 1;
    PlayerPhysicsSnapshot snapshot;
};

struct ModState {
    float tps = 240.f;
    double accumulator = 0.0;
    uint32_t currentTick = 0;
    bool velocityUnrounding = false;
    bool physics21 = false;
    bool updatingTpsFrom21 = false;
    bool syncHitboxes = true;
    PlayerPhysicsSnapshot savedPhysics;
    bool hasSavedPhysics = false;

    BotMode botMode = BotMode::Off;
    std::vector<MacroEvent> macroEvents;
    size_t playbackIndex = 0;

    bool autoClickerEnabled = false;
    int holdFrames = 1;
    int releaseFrames = 1;
    int clickFrameCounter = 0;
    bool clickHoldPhase = true;

    bool swiftClicksEnabled = false;
    int dashOrbCount = 0;
    int pendingSwiftClicks = 0;

    bool autoUfoStraightFly = false;
    float ufoTargetY = 105.f;
    bool autoShipStraightFly = false;
    bool shipMicroHolding = false;

    bool noclipEnabled = false;
    NoclipTarget noclipTarget = NoclipTarget::Both;

    int renderFps = 60;
    int renderWidth = 1920;
    int renderHeight = 1080;
    std::string videoCodec = "libx264";
    int crfOrBitrate = 18;
    std::string outputPath = "renders/showcase.mp4";
    bool includeAudio = true;

    static ModState& get();

    void setPhysics21(bool enabled);
    void applyTpsInput(float newTps);
    std::string formatPosition5(float x, float y) const;
    void copyPositionToClipboard(float x, float y) const;
    void resetAttemptCounters();
};