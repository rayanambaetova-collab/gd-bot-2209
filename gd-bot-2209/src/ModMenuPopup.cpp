#include "ModMenuPopup.hpp"

using namespace geode::prelude;

bool ModMenuPopup::init() {
    if (!Popup::init(360.f, 240.f)) {
        return false;
    }

    this->setTitle("GD Bot & Renderer v6");

    auto winSize = m_mainLayer->getContentSize();

    auto toggleBtn = CCMenuItemToggler::createWithStandardSprites(
        this,
        menu_selector(ModMenuPopup::onToggleBot),
        0.85f
    );

    auto label = CCLabelBMFont::create("Enable Bot", "bigFont.fnt");
    label->setScale(0.5f);
    label->setAnchorPoint({ 0.f, 0.5f });

    auto menu = CCMenu::create();
    menu->setPosition({ 0.f, 0.f });

    toggleBtn->setPosition({ winSize.width / 2.f - 70.f, winSize.height / 2.f });
    label->setPosition({ winSize.width / 2.f - 45.f, winSize.height / 2.f });

    menu->addChild(toggleBtn);
    m_mainLayer->addChild(menu);
    m_mainLayer->addChild(label);

    return true;
}

void ModMenuPopup::onToggleBot(CCObject* sender) {
    auto toggler = static_cast<CCMenuItemToggler*>(sender);
    bool enabled = !toggler->isToggled();
    log::info("GD Bot toggled: {}", enabled);
}

ModMenuPopup* ModMenuPopup::create() {
    auto ret = new ModMenuPopup();
    if (ret->init()) {
        ret->autorelease();
        return ret;
    }
    delete ret;
    return nullptr;
}
