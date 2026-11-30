#include <Geode/Geode.hpp>
#include <Geode/modify/CCKeyboardDispatcher.hpp>
#include "ModMenuPopup.hpp"

using namespace geode::prelude;

class $modify(BotKeyboardDispatcher, CCKeyboardDispatcher) {
    bool dispatchKeyboardMSG(cocos2d::enumKeyCodes key, bool down, bool isKeyRepeat, double timestamp) {
        if (down && !isKeyRepeat && key == cocos2d::KEY_F2) {
            auto scene = CCDirector::sharedDirector()->getRunningScene();
            bool alreadyOpen = false;

            if (scene) {
                for (auto obj : scene->getChildrenExt()) {
                    if (dynamic_cast<ModMenuPopup*>(obj)) {
                        alreadyOpen = true;
                        break;
                    }
                }
            }

            if (!alreadyOpen) {
                if (auto popup = ModMenuPopup::create()) {
                    popup->show();
                }
            }
            return true;
        }

        return CCKeyboardDispatcher::dispatchKeyboardMSG(key, down, isKeyRepeat, timestamp);
    }
};
