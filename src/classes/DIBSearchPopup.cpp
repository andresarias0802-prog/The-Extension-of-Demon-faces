#include "DIBSearchPopup.hpp"
#include "../DemonsInBetween.hpp"
#include "../Faces.hpp"
#include <Geode/binding/ButtonSprite.hpp>
#include <algorithm>
#include <jasmine/mod.hpp>
#include <jasmine/nodes.hpp>

using namespace geode::prelude;
using namespace jasmine::mod;
using namespace jasmine::nodes;

DIBSearchPopup* DIBSearchPopup::create() {
    auto ret = new DIBSearchPopup();
    if (ret->init()) {
        ret->autorelease();
        return ret;
    }
    delete ret;
    return nullptr;
}

bool DIBSearchPopup::init() {
    if (!Popup::init(370.0f, 280.0f)) return false;

    setID("DIBSearchPopup");
    setTitle("Quick Search");
    m_title->setID("quick-search-title");
    m_mainLayer->setID("main-layer");
    m_buttonMenu->setID("button-menu");
    m_bgSprite->setID("background");
    m_closeBtn->setID("close-button");
    m_noElasticity = true;

    auto arrows = CCMenu::create();
    arrows->setPosition({ 0.0f, 0.0f });
    m_mainLayer->addChild(arrows);

    auto prevButton = CCMenuItemSpriteExtra::create(ButtonSprite::create("<"), this, menu_selector(DIBSearchPopup::onPrevPage));
    prevButton->setPosition({ 25.0f, 130.0f });
    prevButton->setID("prev-button");
    arrows->addChild(prevButton);

    auto nextButton = CCMenuItemSpriteExtra::create(ButtonSprite::create(">"), this, menu_selector(DIBSearchPopup::onNextPage));
    nextButton->setPosition({ 345.0f, 130.0f });
    nextButton->setID("next-button");
    arrows->addChild(nextButton);

    loadPage(0);

    return true;
}

void DIBSearchPopup::loadPage(int page) {
    int faces = DemonsExpansion::faceCount();
    int pages = std::max(1, (faces + 29) / 30);
    m_page = ((page % pages) + pages) % pages;

    if (auto old = m_mainLayer->getChildByID("search-buttons")) old->removeFromParent();

    auto table = TableNode::create(6, 5, 400.0f, 290.0f, "search-button-row");
    table->setPosition({ 185.0f, 130.0f });
    table->setScale(0.825f);
    table->setID("search-buttons");
    m_mainLayer->addChild(table);

    for (int i = 0; i < 30; i++) {
        int face = m_page * 30 + i;
        if (face >= faces) break;
        auto frame = DemonsExpansion::faceFrame(face, GJDifficultyName::Long, GJFeatureState::None);
        auto button = CCMenuItemSpriteExtra::create(
            CCSprite::createWithSpriteFrameName(frame.c_str()),
            this, menu_selector(DIBSearchPopup::onSearch)
        );
        button->setTag(face + 1);
        button->setID(fmt::format("search-button-{}", face + 1));
        table->addButton(button);
    }

    table->updateAllLayouts();
}

void DIBSearchPopup::onPrevPage(CCObject* sender) {
    loadPage(m_page - 1);
}

void DIBSearchPopup::onNextPage(CCObject* sender) {
    loadPage(m_page + 1);
}

void DIBSearchPopup::onSearch(CCObject* sender) {
    if (auto scene = DemonsInBetween::browseScene(sender->getTag())) {
        CCDirector::get()->pushScene(CCTransitionFade::create(0.5f, scene));
    }
}
