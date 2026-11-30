#pragma once

#include <Geode/Geode.hpp>
#include <Geode/ui/Popup.hpp>

class ModMenuPopup : public geode::Popup {
protected:
    bool init() override;
    void onToggleBot(cocos2d::CCObject* sender);

public:
    static ModMenuPopup* create();
};
