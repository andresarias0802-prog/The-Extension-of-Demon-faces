#include <Geode/ui/Popup.hpp>

class DIBSearchPopup : public geode::Popup {
protected:
    int m_page = 0;

    bool init() override;
    void loadPage(int page);
    void onSearch(cocos2d::CCObject* sender);
    void onPrevPage(cocos2d::CCObject* sender);
    void onNextPage(cocos2d::CCObject* sender);
public:
    static DIBSearchPopup* create();
};
