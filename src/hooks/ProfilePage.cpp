#include "../classes/DIBInfoPopup.hpp"
#include <Geode/binding/GJUserScore.hpp>
#include <Geode/modify/ProfilePage.hpp>
#include <jasmine/hook.hpp>

using namespace geode::prelude;

class $modify(DIBProfilePage, ProfilePage) {
    static void onModify(ModifyBase<ModifyDerive<DIBProfilePage, ProfilePage>>& self) {
        jasmine::hook::modify(self.m_hooks, "ProfilePage::onStatInfo", "enable-demon-breakdown");
    }

    void onStatInfo(CCObject* sender) {
        if (sender->getTag() == 3 && m_ownProfile) {
            return DIBInfoPopup::create(DemonsInBetween::createBreakdown())->show();
        }

        ProfilePage::onStatInfo(sender);
    }
};
