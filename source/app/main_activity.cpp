#include "main_activity.hpp"

#include <algorithm>

#include "app_state.hpp"
#include "add_mods_page.hpp"
#include "background_music.hpp"
#include "browse_page.hpp"
#include "home_page.hpp"
#include "my_mods_page.hpp"
#include "platform.hpp"
#include "settings_page.hpp"
#include "sysmodules.hpp"
#include "selfupdate.hpp"
#include "ui.hpp"

namespace app {

namespace {

constexpr Page kPages[] = {Page::Browse, Page::Search, Page::AddMods, Page::MyMods, Page::Settings};
const char* kTabNames[] = {"BROWSE", "SEARCH", "ADD MODS", "MY MODS", "SETTINGS"};

// The main menu's line about each.
const char* kAbout[] = {
    "The most popular and newest mods on GameBanana, for Switch and for PC. Pick one and it's installed here.",
    "Look for a mod by its name, its author or its number.",
    "Install from the SD card, a GameBanana number or a link sent from your phone.",
    "Turn your mods on and off, and choose which one wins when two change the same thing.",
    "This menu's design, the music, the game's language, updates and more.",
};

int pageIndex(Page p) {
    for (int i = 0; i < 5; ++i)
        if (kPages[i] == p) return i;
    return 0;
}

}  // namespace

MainActivity::~MainActivity() {
    AppState::get().gameChanged()->unsubscribe(gameSub_);
    AppState::get().libraryChanged()->unsubscribe(libSub_);
    AppState::get().designChanged()->unsubscribe(designSub_);
}

brls::View* MainActivity::createContentView() {
    auto* root = new p5::Root();
    root_ = root;
    root->setDimensions(brls::Application::ORIGINAL_WINDOW_WIDTH, brls::Application::ORIGINAL_WINDOW_HEIGHT);

    header_ = new p5::Header();
    header_->onTab = [this](int i) {
        if (AppState::get().installBusy()) return;
        showPage(kPages[i]);
    };
    header_->onMenu = [this] {
        if (!AppState::get().installBusy()) goHome();
    };
    root->addView(header_);

    content_ = new p5::PageHolder();
    content_->setGrow(1);
    content_->setAlignItems(brls::AlignItems::STRETCH);
    content_->setPadding(10, 0, 4, 0);
    root->addView(content_);
    sink_ = new ui::FocusSink();
    root->addView(sink_);

    auto* hints = new p5::HintBar();
    hints->status = [] {
        auto& st = AppState::get();
        return formatSize(st.freeSpace()) + " FREE  ·  COMPENDIUM " APP_VERSION;
    };
    root->addView(hints);
    auto* song = new p5::NowPlaying();
    song->song = [] {
        auto n = music::now();
        return p5::NowPlaying::Song{n.serial, n.track.title, n.track.artist, n.playing};
    };
    root->addView(song);
    root->addView(new p5::Toasts());

    // ZL / ZR move between the pages, like tabs (L and R are the pages' own).
    root->registerAction("", brls::BUTTON_LT, [this](brls::View*) {
        stepPage(-1);
        return true;
    }, true);
    root->registerAction("", brls::BUTTON_RT, [this](brls::View*) {
        stepPage(+1);
        return true;
    }, true);
    gameSub_ = AppState::get().gameChanged()->subscribe([this] {
        music::enter(AppState::get().game());  // the new section's songs, in a new order
        showPage(page_);
        p5::notify(std::string("Switched to ") + std::string(mm::gameInfo(AppState::get().game()).displayName));
    });
    libSub_ = AppState::get().libraryChanged()->subscribe([this] { refreshHeader(); });

    // Another menu design: the page is made again in it.
    designSub_ = AppState::get().designChanged()->subscribe([this] {
        showPage(page_);
        p5::notify("Menu: " + std::string(AppState::get().design().name));
    });

    showPage(AppState::get().look().mainMenu ? Page::Home : Page::Browse, false);
    return root;
}

void MainActivity::stepPage(int delta) {
    if (AppState::get().installBusy()) {
        p5::notify("Wait for the current change to finish");
        return;
    }
    // From the main menu: ZR to the first page, ZL to the last.
    int from = page_ == Page::Home ? (delta > 0 ? -1 : 5) : pageIndex(page_);
    int i = (from + delta + 5) % 5;
    showPage(kPages[i]);
}

void MainActivity::refreshHeader() {
    auto& st = AppState::get();
    std::string sub;
    switch (page_) {
        case Page::Home: break;
        case Page::Browse: sub = "GAMEBANANA"; break;
        case Page::Search: sub = "GAMEBANANA"; break;
        case Page::AddMods: sub = "INBOX · LINKS · GITHUB"; break;
        case Page::MyMods: {
            auto n = st.mods(st.game()).size();
            sub = std::to_string(n) + (n == 1 ? " MOD" : " MODS");
            break;
        }
        case Page::Settings: sub = "VERSION " APP_VERSION; break;
    }
    header_->setPage(kTabNames[pageIndex(page_)], sub);
    // Numbers on the tabs: files waiting in the inbox, mods installed.
    int inbox = 0;
    std::error_code ec;
    for (auto it = mm::fs::directory_iterator(st.inboxDir(), ec); !ec && it != mm::fs::directory_iterator(); it.increment(ec)) {
        auto name = it->path().filename().string();
        if (!name.empty() && name[0] != '.') ++inbox;
    }
    header_->setTabs({std::begin(kTabNames), std::end(kTabNames)}, pageIndex(page_),
                     {0, 0, inbox, int(st.mods(st.game()).size()), 0});
    auto version = st.gameVersion(st.game());
    if (home_) {
        int on = 0, all = 0;
        for (const auto* m : st.mods(st.game())) {
            ++all;
            on += m->enabled;
        }
        home_->setNumbers(on, all, inbox);
        home_->setGame(mm::toUpper(std::string(mm::gameInfo(st.game()).displayName)), version.empty() ? "NOT INSTALLED" : "VER. " + version);
    }
    header_->setGameTag(std::string(mm::gameInfo(st.game()).shortName), version.empty() ? "NOT INSTALLED" : "VER. " + version);
}

void MainActivity::onContentAvailable() {
    // Entering the game's section: its music starts, in an order of its own this time.
    brls::delay(500, [] { music::enter(AppState::get().game()); });
    brls::delay(1200, [this] { checkModLoaderCrashes(); });
    brls::delay(1800, [this] { checkGameFiles(); });
    brls::delay(2600, [this] { checkForUpdate(); });
    // Browse loads its list: it picks focus up from the sink once it's there. The main menu is ready.
    if (!home_ || !ui::tryFocus(home_)) sink_->park();
}

// A new version of the app on GitHub: say so once (Settings has the button).
void MainActivity::checkForUpdate() {
    auto& st = AppState::get();
    if (!st.settings().checkUpdates || platform::selfNro().empty()) return;
    st.checkForUpdate([](std::optional<mm::selfupdate::Release> r, const std::string&) {
        auto& st = AppState::get();
        if (!r || r->version == st.settings().skippedUpdate) return;
        p5::notify("Compendium " + r->version + " is out! Update it from Settings.");
    });
}

// Opened from the game (holding R): say whether its own files could be read.
void MainActivity::checkGameFiles() {
    auto& st = AppState::get();
    if (!platform::runningAsGame(st.game())) return;
    if (!st.backgroundTask().empty() || brls::Application::getActivitiesStack().size() > 1 || st.installBusy()) {
        brls::delay(500, [this] { checkGameFiles(); });
        return;
    }
    auto status = st.originalsStatus();
    if (status.rfind("Kept", 0) == 0)
        p5::notify("Read the game's own files: mods will keep its PATCH1 files");
    else if (status != "Not read yet") {
        auto* dialog = new p5::Dialog("The app was opened from Persona 5 Royal, but couldn't read the game's own files: " + status +
                                        "\n\n" + AppState::gameFilesSteps());
        dialog->addButton("OK", [] {});
        dialog->open();
    }
}

// If Atmosphère's mod loader crashed since the last check (the game wouldn't start with
// mods on), explain the usual cause: the app itself never sees that crash happen.
void MainActivity::checkModLoaderCrashes() {
    if (brls::Application::getActivitiesStack().size() > 1 || AppState::get().installBusy()) {
        brls::delay(500, [this] { checkModLoaderCrashes(); });
        return;
    }
    auto reports = mm::modLoaderCrashReports(platform::sdRoot());
    auto& seen = AppState::get().settings().seenCrashReports;
    bool firstCheck = !seen.has_value();
    bool fresh = false;
    if (!firstCheck)
        for (const auto& r : reports) fresh |= std::find(seen->begin(), seen->end(), r) == seen->end();
    if (firstCheck || fresh || reports.size() != seen->size()) {
        seen = reports;
        AppState::get().saveSettings();
    }
    if (!fresh) return;  // the first check only records what's there already
    auto* dialog = new p5::Dialog(
        "Atmosphère crashed while loading mods (Program ID 010041544D530000), so a game couldn't start.\n\n"
        "This is usually not caused by the mod. Background add-ons (sysmodules) can use up the memory "
        "Atmosphère needs to load mods. Try turning them off in Settings, restart the Switch and launch "
        "the game again.");
    dialog->addButton("Later", [] {});
    dialog->addButton("Open Settings", [this] {
        if (AppState::get().installBusy()) return;
        showPage(Page::Settings);
        // The dialog hands focus back to where it was once it has closed; move it after that.
        brls::sync([this] { ui::tryFocus(content_); });
    });
    dialog->open();
}

void MainActivity::switchGame() {
    if (AppState::get().installBusy()) {
        p5::notify("Wait for the current change to finish");
        return;
    }
    if (mm::kGames.size() > 1) {
        auto& st = AppState::get();
        size_t i = 0;
        while (i < mm::kGames.size() && mm::kGames[i].game != st.game()) ++i;
        st.setGame(mm::kGames[(i + 1) % mm::kGames.size()].game);
        return;
    }
    std::string planned;
    for (const auto& g : mm::kPlannedGames) planned += (planned.empty() ? "" : ", ") + std::string(g.displayName);
    p5::notify("Only Persona 5 Royal for now. Coming later: " + planned);
}


void MainActivity::goHome() {
    // Next frame: this is called from a view of the page that goes away.
    brls::sync([this] {
        if (page_ != Page::Home && !AppState::get().installBusy()) showPage(Page::Home);
    });
}

void MainActivity::showPage(Page page, bool focusIt) {
    const auto& look = AppState::get().look();
    if (page == Page::Home && !look.mainMenu) page = Page::Browse;
    page_ = page;
    if (page != Page::Home) last_ = page;
    ui::parkFocusIfInside(content_, sink_);
    content_->clearViews();
    home_ = nullptr;
    // The room each design's header takes, and where its stage splits.
    header_->setHeight(look.header == mm::HeaderStyle::Cutouts ? 100 : 122);
    header_->setVisibility(page == Page::Home ? brls::Visibility::GONE : brls::Visibility::VISIBLE);
    root_->setSplit(page == Page::Home ? 790 : page == Page::Settings ? 338 : 752);
    root_->wipe();
    content_->enter();
    // B: back to the main menu; with none, and nothing left to go back from, it stays put.
    if (look.mainMenu && page != Page::Home)
        content_->registerAction("Menu", brls::BUTTON_B, [this](brls::View*) {
            goHome();
            return true;
        });
    else
        content_->registerAction("", brls::BUTTON_B, [](brls::View*) { return true; }, true);
    brls::View* view = nullptr;
    switch (page) {
        case Page::Home: {
            std::vector<HomePage::Entry> entries;
            for (int i = 0; i < 5; ++i) entries.push_back({kTabNames[i], kAbout[i]});
            home_ = new HomePage(entries, pageIndex(last_), [this](int i) {
                if (page_ == Page::Home) showPage(kPages[i]);
            });
            view = home_;
            break;
        }
        case Page::Browse: {
            auto* browse = new BrowsePage(false);
            browse->onSearch = [this] {
                showPage(Page::Search);
                if (auto* search = dynamic_cast<BrowsePage*>(content_->getChildren().front())) {
                    ui::tryFocus(search);
                    search->openSearchKeyboard();
                }
            };
            view = browse;
            break;
        }
        case Page::Search: view = new BrowsePage(true); break;
        case Page::AddMods: view = new AddModsPage(); break;
        case Page::MyMods: view = new MyModsPage(); break;
        case Page::Settings: view = new SettingsPage(); break;
    }
    content_->addView(view);
    refreshHeader();
    // Pages that are still loading pick focus up from the sink themselves.
    if (focusIt && !ui::tryFocus(view)) sink_->park();
}

}  // namespace app
