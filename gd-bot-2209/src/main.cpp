#include <Geode/Geode.hpp>
#include <Geode/modify/AppDelegate.hpp>
#include "ModMenuPopup.hpp"

using namespace geode::prelude;

class $modify(BotKeybindAppDelegate, AppDelegate) {
    void keyDown(cocos2d::enumKeyCodes key) {
        if (key == cocos2d::KEY_F2) {
            auto scene = CCDirector::sharedDirector()->getRunningScene();
            bool alreadyOpen = false;

            if (scene && scene->getChildrenCount() > 0) {
                CCObject* obj = nullptr;
                CCARRAY_FOREACH(scene->getChildren(), obj) {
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
            return;
        }

        AppDelegate::keyDown(key);
    }
};
