#pragma once

#include <borealis.hpp>

#include "p5_stage.hpp"
#include "p5_views.hpp"
#include "ui.hpp"

namespace app {

enum class Page { Home, Browse, Search, AddMods, MyMods, Settings };

// The one screen: the header with the pages as tabs (ZL / ZR), the page, and the button bar,
// over the city or the stage. Designs with a main menu open on it, and B goes back to it.
class MainActivity : public brls::Activity {
public:
    MainActivity() = default;
    ~MainActivity() override;
    brls::View* createContentView() override;
    void onContentAvailable() override;

private:
    void showPage(Page page, bool focusIt = true);
    void stepPage(int delta);
    void refreshHeader();
    void goHome();
    class HomePage* home_ = nullptr;  // while the main menu is shown
    Page last_ = Page::Browse;        // the page the main menu starts on
    void switchGame();
    void checkModLoaderCrashes();
    void checkGameFiles();
    void checkForUpdate();

    Page page_ = Page::Browse;
    p5::Root* root_ = nullptr;
    p5::Header* header_ = nullptr;
    p5::PageHolder* content_ = nullptr;
    ui::FocusSink* sink_ = nullptr;
    brls::VoidEvent::Subscription gameSub_, libSub_, designSub_;
};

}  // namespace app
