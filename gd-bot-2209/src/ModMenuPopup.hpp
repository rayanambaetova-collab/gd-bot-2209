#pragma once
#include <Geode/Geode.hpp>
#include <Geode/ui/Popup.hpp>
#include "ModState.hpp"

class ModMenuPopup : public geode::Popup {
protected:
    MenuTab m_activeTab = MenuTab::PhysicsTPS;
    cocos2d::CCLayer* m_contentLayer = nullptr;

    CCMenuItemToggler* m_velUnroundToggle = nullptr;
    CCMenuItemToggler* m_physics21Toggle = nullptr;
    CCTextInputNode* m_tpsInput = nullptr;
    cocos2d::CCLabelBMFont* m_clickFramesLabel = nullptr;
    cocos2d::CCLabelBMFont* m_renderStatusLabel = nullptr;

    bool init(float width, float height);
    void switchTab(MenuTab tab);
    void rebuildTabContent();
    void syncControlsState();

    void buildPhysicsTab();
    void buildBotTab();
    void buildStraightFlyTab();
    void buildNoclipRenderTab();

    void onTabBtn(cocos2d::CCObject* sender);
    void onApplyTps(cocos2d::CCObject*);
    void onToggleVelUnround(cocos2d::CCObject*);
    void onTogglePhysics21(cocos2d::CCObject*);
    void onCopyPhysics(cocos2d::CCObject*);
    void onPastePhysics(cocos2d::CCObject*);
    void onCopyPos(cocos2d::CCObject*);

    void onToggleAutoClicker(cocos2d::CCObject*);
    void onHoldMinus(cocos2d::CCObject*);
    void onHoldPlus(cocos2d::CCObject*);
    void onRelMinus(cocos2d::CCObject*);
    void onRelPlus(cocos2d::CCObject*);
    void onToggleSwiftClicks(cocos2d::CCObject*);

    void onToggleUfoFly(cocos2d::CCObject*);
    void onUfoYMinus(cocos2d::CCObject*);
    void onUfoYPlus(cocos2d::CCObject*);
    void onToggleShipFly(cocos2d::CCObject*);

    void onToggleNoclip(cocos2d::CCObject*);
    void onCycleNoclipTarget(cocos2d::CCObject*);
    void onStartRender(cocos2d::CCObject*);
    void onStopRender(cocos2d::CCObject*);
    void onCycleRenderFps(cocos2d::CCObject*);

public:
    static ModMenuPopup* create();
};
