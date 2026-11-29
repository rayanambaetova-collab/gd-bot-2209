#include "ModMenuPopup.hpp"
#include "BotMechanics.hpp"
#include "RenderEngine.hpp"
#include <cstdlib>
#include <cstdio>

using namespace geode::prelude;

ModMenuPopup* ModMenuPopup::create() {
    auto ret = new ModMenuPopup();
    if (ret && ret->init(440.f, 290.f)) {
        ret->autorelease();
        return ret;
    }
    CC_SAFE_DELETE(ret);
    return nullptr;
}

bool ModMenuPopup::init(float width, float height) {
    if (!Popup::init(width, height)) {
        return false;
    }

    this->setTitle("GD Bot & Renderer v6");

    auto winSize = m_mainLayer->getContentSize();
    auto tabMenu = CCMenu::create();
    tabMenu->setPosition({ winSize.width / 2.f, winSize.height - 46.f });

    struct TabDef {
        const char* title;
        MenuTab tab;
    };

    TabDef tabs[] = {
        { "Physics", MenuTab::PhysicsTPS },
        { "Bot/Clicks", MenuTab::BotClicks },
        { "Straight", MenuTab::StraightFly },
        { "Noclip/Rec", MenuTab::NoclipRender }
    };

    float startX = -150.f;
    float stepX = 100.f;

    for (int i = 0; i < 4; ++i) {
        auto spr = ButtonSprite::create(tabs[i].title, "goldFont.fnt", "GJ_button_04.png", .7f);
        auto btn = CCMenuItemSpriteExtra::create(
            spr, this,
            menu_selector(ModMenuPopup::onTabBtn)
        );
        btn->setTag(static_cast<int>(tabs[i].tab));
        btn->setPosition({ startX + i * stepX, 0.f });
        tabMenu->addChild(btn);
    }

    m_mainLayer->addChild(tabMenu);

    m_contentLayer = CCLayer::create();
    m_contentLayer->setContentSize({ 400.f, 200.f });
    m_contentLayer->setPosition({ 20.f, 18.f });
    m_mainLayer->addChild(m_contentLayer);

    rebuildTabContent();
    return true;
}

void ModMenuPopup::onTabBtn(CCObject* sender) {
    if (!sender) return;
    switchTab(static_cast<MenuTab>(sender->getTag()));
}

void ModMenuPopup::switchTab(MenuTab tab) {
    m_activeTab = tab;
    rebuildTabContent();
}

void ModMenuPopup::rebuildTabContent() {
    if (!m_contentLayer) return;
    m_contentLayer->removeAllChildren();
    m_velUnroundToggle = nullptr;
    m_physics21Toggle = nullptr;
    m_tpsInput = nullptr;
    m_clickFramesLabel = nullptr;
    m_renderStatusLabel = nullptr;

    switch (m_activeTab) {
        case MenuTab::PhysicsTPS: buildPhysicsTab(); break;
        case MenuTab::BotClicks: buildBotTab(); break;
        case MenuTab::StraightFly: buildStraightFlyTab(); break;
        case MenuTab::NoclipRender: buildNoclipRenderTab(); break;
    }
    syncControlsState();
}

void ModMenuPopup::syncControlsState() {
    auto& state = ModState::get();

    if (m_tpsInput) {
        char buf[32];
        std::snprintf(buf, sizeof(buf), "%.0f", static_cast<double>(state.tps));
        m_tpsInput->setString(buf);
    }

    if (m_physics21Toggle) {
        m_physics21Toggle->toggle(state.physics21);
    }

    if (m_velUnroundToggle) {
        m_velUnroundToggle->toggle(state.physics21 ? true : state.velocityUnrounding);
        m_velUnroundToggle->setEnabled(!state.physics21);
        m_velUnroundToggle->setOpacity(state.physics21 ? 130 : 255);
    }

    if (m_clickFramesLabel) {
        char info[96];
        std::snprintf(info, sizeof(info), "Hold: %d f | Release: %d f", state.holdFrames, state.releaseFrames);
        m_clickFramesLabel->setString(info);
    }

    if (m_renderStatusLabel) {
        bool rec = RenderEngine::get().isRecording();
        m_renderStatusLabel->setString(rec ? "Status: RECORDING" : "Status: IDLE");
    }
}

void ModMenuPopup::buildPhysicsTab() {
    auto menu = CCMenu::create();
    menu->setPosition({ 0.f, 0.f });
    m_contentLayer->addChild(menu);

    auto tpsLbl = CCLabelBMFont::create("TPS:", "bigFont.fnt");
    tpsLbl->setScale(0.5f);
    tpsLbl->setPosition({ 45.f, 172.f });
    m_contentLayer->addChild(tpsLbl);

    m_tpsInput = CCTextInputNode::create(85.f, 26.f, "240", "chatFont.fnt");
    m_tpsInput->setPosition({ 115.f, 172.f });
    m_contentLayer->addChild(m_tpsInput);

    auto applyTpsBtn = CCMenuItemSpriteExtra::create(
        ButtonSprite::create("Set TPS", "goldFont.fnt", "GJ_button_01.png", .6f),
        this, menu_selector(ModMenuPopup::onApplyTps)
    );
    applyTpsBtn->setPosition({ 195.f, 172.f });
    menu->addChild(applyTpsBtn);

    auto vuLbl = CCLabelBMFont::create("Velocity Unrounding (240 TPS)", "bigFont.fnt");
    vuLbl->setScale(0.45f);
    vuLbl->setAnchorPoint({ 0.f, 0.5f });
    vuLbl->setPosition({ 55.f, 136.f });
    m_contentLayer->addChild(vuLbl);

    m_velUnroundToggle = CCMenuItemToggler::createWithStandardSprites(
        this, menu_selector(ModMenuPopup::onToggleVelUnround), 0.75f
    );
    m_velUnroundToggle->setPosition({ 25.f, 136.f });
    menu->addChild(m_velUnroundToggle);

    auto p21Lbl = CCLabelBMFont::create("2.1 Physics (Locks VU + TPS x4)", "bigFont.fnt");
    p21Lbl->setScale(0.45f);
    p21Lbl->setAnchorPoint({ 0.f, 0.5f });
    p21Lbl->setPosition({ 55.f, 102.f });
    m_contentLayer->addChild(p21Lbl);

    m_physics21Toggle = CCMenuItemToggler::createWithStandardSprites(
        this, menu_selector(ModMenuPopup::onTogglePhysics21), 0.75f
    );
    m_physics21Toggle->setPosition({ 25.f, 102.f });
    menu->addChild(m_physics21Toggle);

    auto savePhysBtn = CCMenuItemSpriteExtra::create(
        ButtonSprite::create("Copy Physics", "goldFont.fnt", "GJ_button_01.png", .58f),
        this, menu_selector(ModMenuPopup::onCopyPhysics)
    );
    savePhysBtn->setPosition({ 75.f, 58.f });
    menu->addChild(savePhysBtn);

    auto loadPhysBtn = CCMenuItemSpriteExtra::create(
        ButtonSprite::create("Paste Physics", "goldFont.fnt", "GJ_button_01.png", .58f),
        this, menu_selector(ModMenuPopup::onPastePhysics)
    );
    loadPhysBtn->setPosition({ 195.f, 58.f });
    menu->addChild(loadPhysBtn);

    auto copyPosBtn = CCMenuItemSpriteExtra::create(
        ButtonSprite::create("Copy Pos (%.5f)", "goldFont.fnt", "GJ_button_02.png", .58f),
        this, menu_selector(ModMenuPopup::onCopyPos)
    );
    copyPosBtn->setPosition({ 135.f, 20.f });
    menu->addChild(copyPosBtn);
}

void ModMenuPopup::buildBotTab() {
    auto& state = ModState::get();
    auto menu = CCMenu::create();
    menu->setPosition({ 0.f, 0.f });
    m_contentLayer->addChild(menu);

    auto acToggle = CCMenuItemToggler::createWithStandardSprites(
        this, menu_selector(ModMenuPopup::onToggleAutoClicker), 0.75f
    );
    acToggle->toggle(state.autoClickerEnabled);
    acToggle->setPosition({ 25.f, 170.f });
    menu->addChild(acToggle);

    auto acLbl = CCLabelBMFont::create("Auto Clicker (Hold / Release frames)", "bigFont.fnt");
    acLbl->setScale(0.45f);
    acLbl->setAnchorPoint({ 0.f, 0.5f });
    acLbl->setPosition({ 55.f, 170.f });
    m_contentLayer->addChild(acLbl);

    m_clickFramesLabel = CCLabelBMFont::create("", "chatFont.fnt");
    m_clickFramesLabel->setScale(0.75f);
    m_clickFramesLabel->setAnchorPoint({ 0.f, 0.5f });
    m_clickFramesLabel->setPosition({ 25.f, 140.f });
    m_contentLayer->addChild(m_clickFramesLabel);

    auto holdMinus = CCMenuItemSpriteExtra::create(
        ButtonSprite::create("Hold -", "goldFont.fnt", "GJ_button_04.png", .55f),
        this, menu_selector(ModMenuPopup::onHoldMinus)
    );
    holdMinus->setPosition({ 55.f, 108.f });
    menu->addChild(holdMinus);

    auto holdPlus = CCMenuItemSpriteExtra::create(
        ButtonSprite::create("Hold +", "goldFont.fnt", "GJ_button_04.png", .55f),
        this, menu_selector(ModMenuPopup::onHoldPlus)
    );
    holdPlus->setPosition({ 125.f, 108.f });
    menu->addChild(holdPlus);

    auto relMinus = CCMenuItemSpriteExtra::create(
        ButtonSprite::create("Rel -", "goldFont.fnt", "GJ_button_04.png", .55f),
        this, menu_selector(ModMenuPopup::onRelMinus)
    );
    relMinus->setPosition({ 205.f, 108.f });
    menu->addChild(relMinus);

    auto relPlus = CCMenuItemSpriteExtra::create(
        ButtonSprite::create("Rel +", "goldFont.fnt", "GJ_button_04.png", .55f),
        this, menu_selector(ModMenuPopup::onRelPlus)
    );
    relPlus->setPosition({ 275.f, 108.f });
    menu->addChild(relPlus);

    auto scToggle = CCMenuItemToggler::createWithStandardSprites(
        this, menu_selector(ModMenuPopup::onToggleSwiftClicks), 0.75f
    );
    scToggle->toggle(state.swiftClicksEnabled);
    scToggle->setPosition({ 25.f, 64.f });
    menu->addChild(scToggle);

    auto scLbl = CCLabelBMFont::create("Swift Clicks (Wave Dash Orb Counter)", "bigFont.fnt");
    scLbl->setScale(0.45f);
    scLbl->setAnchorPoint({ 0.f, 0.5f });
    scLbl->setPosition({ 55.f, 64.f });
    m_contentLayer->addChild(scLbl);
}

void ModMenuPopup::buildStraightFlyTab() {
    auto& state = ModState::get();
    auto menu = CCMenu::create();
    menu->setPosition({ 0.f, 0.f });
    m_contentLayer->addChild(menu);

    auto ufoToggle = CCMenuItemToggler::createWithStandardSprites(
        this, menu_selector(ModMenuPopup::onToggleUfoFly), 0.75f
    );
    ufoToggle->toggle(state.autoUfoStraightFly);
    ufoToggle->setPosition({ 25.f, 165.f });
    menu->addChild(ufoToggle);

    auto ufoLbl = CCLabelBMFont::create("Auto UFO Straight Fly (Black Orbs + TPS)", "bigFont.fnt");
    ufoLbl->setScale(0.44f);
    ufoLbl->setAnchorPoint({ 0.f, 0.5f });
    ufoLbl->setPosition({ 55.f, 165.f });
    m_contentLayer->addChild(ufoLbl);

    auto yDown = CCMenuItemSpriteExtra::create(
        ButtonSprite::create("Target Y -5", "goldFont.fnt", "GJ_button_04.png", .55f),
        this, menu_selector(ModMenuPopup::onUfoYMinus)
    );
    yDown->setPosition({ 75.f, 128.f });
    menu->addChild(yDown);

    auto yUp = CCMenuItemSpriteExtra::create(
        ButtonSprite::create("Target Y +5", "goldFont.fnt", "GJ_button_04.png", .55f),
        this, menu_selector(ModMenuPopup::onUfoYPlus)
    );
    yUp->setPosition({ 185.f, 128.f });
    menu->addChild(yUp);

    auto shipToggle = CCMenuItemToggler::createWithStandardSprites(
        this, menu_selector(ModMenuPopup::onToggleShipFly), 0.75f
    );
    shipToggle->toggle(state.autoShipStraightFly);
    shipToggle->setPosition({ 25.f, 78.f });
    menu->addChild(shipToggle);

    auto shipLbl = CCLabelBMFont::create("Auto Ship Straight Fly (Micro-clicks)", "bigFont.fnt");
    shipLbl->setScale(0.44f);
    shipLbl->setAnchorPoint({ 0.f, 0.5f });
    shipLbl->setPosition({ 55.f, 78.f });
    m_contentLayer->addChild(shipLbl);
}

void ModMenuPopup::buildNoclipRenderTab() {
    auto& state = ModState::get();
    auto menu = CCMenu::create();
    menu->setPosition({ 0.f, 0.f });
    m_contentLayer->addChild(menu);

    auto ncToggle = CCMenuItemToggler::createWithStandardSprites(
        this, menu_selector(ModMenuPopup::onToggleNoclip), 0.75f
    );
    ncToggle->toggle(state.noclipEnabled);
    ncToggle->setPosition({ 25.f, 174.f });
    menu->addChild(ncToggle);

    const char* targetName = "Both";
    if (state.noclipTarget == NoclipTarget::Player1) targetName = "P1 Only";
    else if (state.noclipTarget == NoclipTarget::Player2) targetName = "P2 Only";

    char ncBuf[64];
    std::snprintf(ncBuf, sizeof(ncBuf), "Noclip (%s)", targetName);

    auto ncBtn = CCMenuItemSpriteExtra::create(
        ButtonSprite::create(ncBuf, "goldFont.fnt", "GJ_button_04.png", .55f),
        this, menu_selector(ModMenuPopup::onCycleNoclipTarget)
    );
    ncBtn->setPosition({ 150.f, 174.f });
    menu->addChild(ncBtn);

    m_renderStatusLabel = CCLabelBMFont::create("Status: IDLE", "chatFont.fnt");
    m_renderStatusLabel->setScale(0.8f);
    m_renderStatusLabel->setAnchorPoint({ 0.f, 0.5f });
    m_renderStatusLabel->setPosition({ 25.f, 125.f });
    m_contentLayer->addChild(m_renderStatusLabel);

    auto startBtn = CCMenuItemSpriteExtra::create(
        ButtonSprite::create("Start Render", "goldFont.fnt", "GJ_button_01.png", .6f),
        this, menu_selector(ModMenuPopup::onStartRender)
    );
    startBtn->setPosition({ 80.f, 82.f });
    menu->addChild(startBtn);

    auto stopBtn = CCMenuItemSpriteExtra::create(
        ButtonSprite::create("Stop Render", "goldFont.fnt", "GJ_button_06.png", .6f),
        this, menu_selector(ModMenuPopup::onStopRender)
    );
    stopBtn->setPosition({ 210.f, 82.f });
    menu->addChild(stopBtn);

    auto fpsBtn = CCMenuItemSpriteExtra::create(
        ButtonSprite::create("Cycle FPS (60/120/240)", "goldFont.fnt", "GJ_button_04.png", .55f),
        this, menu_selector(ModMenuPopup::onCycleRenderFps)
    );
    fpsBtn->setPosition({ 145.f, 38.f });
    menu->addChild(fpsBtn);
}

void ModMenuPopup::onApplyTps(CCObject*) {
    auto& state = ModState::get();
    if (m_tpsInput) {
        float val = static_cast<float>(std::atof(m_tpsInput->getString().c_str()));
        state.applyTpsInput(val);
    }
    syncControlsState();
}

void ModMenuPopup::onToggleVelUnround(CCObject*) {
    auto& state = ModState::get();
    if (state.physics21) {
        state.velocityUnrounding = true;
        syncControlsState();
        return;
    }
    state.velocityUnrounding = !state.velocityUnrounding;
    syncControlsState();
}

void ModMenuPopup::onTogglePhysics21(CCObject*) {
    auto& state = ModState::get();
    state.setPhysics21(!state.physics21);
    syncControlsState();
}

void ModMenuPopup::onCopyPhysics(CCObject*) {
    auto* playLayer = PlayLayer::get();
    if (!playLayer || !playLayer->m_player1) return;

    auto& state = ModState::get();
    state.savedPhysics = BotMechanics::capturePlayerPhysics(playLayer->m_player1, state.currentTick);
    state.hasSavedPhysics = true;
    Notification::create("Physics copied", NotificationIcon::Success)->show();
}

void ModMenuPopup::onPastePhysics(CCObject*) {
    auto* playLayer = PlayLayer::get();
    if (!playLayer || !playLayer->m_player1) return;

    auto& state = ModState::get();
    if (!state.hasSavedPhysics) return;
    BotMechanics::applyPlayerPhysics(playLayer->m_player1, state.savedPhysics);
    Notification::create("Physics applied", NotificationIcon::Success)->show();
}

void ModMenuPopup::onCopyPos(CCObject*) {
    auto* playLayer = PlayLayer::get();
    if (!playLayer || !playLayer->m_player1) return;

    auto pos = playLayer->m_player1->getPosition();
    auto& state = ModState::get();
    state.copyPositionToClipboard(pos.x, pos.y);
    Notification::create(state.formatPosition5(pos.x, pos.y), NotificationIcon::Info)->show();
}

void ModMenuPopup::onToggleAutoClicker(CCObject*) {
    auto& state = ModState::get();
    state.autoClickerEnabled = !state.autoClickerEnabled;
    state.clickFrameCounter = 0;
    state.clickHoldPhase = true;
    syncControlsState();
}

void ModMenuPopup::onHoldMinus(CCObject*) {
    auto& state = ModState::get();
    if (state.holdFrames > 1) state.holdFrames--;
    syncControlsState();
}

void ModMenuPopup::onHoldPlus(CCObject*) {
    auto& state = ModState::get();
    state.holdFrames++;
    syncControlsState();
}

void ModMenuPopup::onRelMinus(CCObject*) {
    auto& state = ModState::get();
    if (state.releaseFrames > 1) state.releaseFrames--;
    syncControlsState();
}

void ModMenuPopup::onRelPlus(CCObject*) {
    auto& state = ModState::get();
    state.releaseFrames++;
    syncControlsState();
}

void ModMenuPopup::onToggleSwiftClicks(CCObject*) {
    auto& state = ModState::get();
    state.swiftClicksEnabled = !state.swiftClicksEnabled;
}

void ModMenuPopup::onToggleUfoFly(CCObject*) {
    auto& state = ModState::get();
    state.autoUfoStraightFly = !state.autoUfoStraightFly;
}

void ModMenuPopup::onUfoYMinus(CCObject*) {
    ModState::get().ufoTargetY -= 5.f;
}

void ModMenuPopup::onUfoYPlus(CCObject*) {
    ModState::get().ufoTargetY += 5.f;
}

void ModMenuPopup::onToggleShipFly(CCObject*) {
    auto& state = ModState::get();
    state.autoShipStraightFly = !state.autoShipStraightFly;
    state.shipMicroHolding = false;
}

void ModMenuPopup::onToggleNoclip(CCObject*) {
    auto& state = ModState::get();
    state.noclipEnabled = !state.noclipEnabled;
}

void ModMenuPopup::onCycleNoclipTarget(CCObject*) {
    auto& state = ModState::get();
    if (state.noclipTarget == NoclipTarget::Both) {
        state.noclipTarget = NoclipTarget::Player1;
    } else if (state.noclipTarget == NoclipTarget::Player1) {
        state.noclipTarget = NoclipTarget::Player2;
    } else {
        state.noclipTarget = NoclipTarget::Both;
    }
    rebuildTabContent();
}

void ModMenuPopup::onStartRender(CCObject*) {
    RenderEngine::get().startRecording();
    syncControlsState();
}

void ModMenuPopup::onStopRender(CCObject*) {
    RenderEngine::get().stopRecording();
    syncControlsState();
}

void ModMenuPopup::onCycleRenderFps(CCObject*) {
    auto& state = ModState::get();
    if (state.renderFps == 60) state.renderFps = 120;
    else if (state.renderFps == 120) state.renderFps = 240;
    else state.renderFps = 60;

    Notification::create(fmt::format("Render FPS: {}", state.renderFps), NotificationIcon::Info)->show();
}
