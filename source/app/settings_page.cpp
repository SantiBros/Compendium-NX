#include "settings_page.hpp"
#include "p5_stage.hpp"
#include "p5_views.hpp"

#include <algorithm>
#include <ctime>

#include "app_state.hpp"
#include "background_music.hpp"
#include "mega_music.hpp"
#include "debug_script.hpp"
#include "log.hpp"
#include "p5rcbt.hpp"
#include "platform.hpp"
#include "sysmodules.hpp"
#include "ui.hpp"

namespace app {

namespace {

uint64_t dirSize(const mm::fs::path& dir) {
    uint64_t total = 0;
    std::error_code ec;
    for (mm::fs::recursive_directory_iterator it(dir, ec), end; it != end; it.increment(ec))
        if (it->is_regular_file(ec)) total += it->file_size(ec);
    return total;
}

// The music's volume: ◀ ▶ (or A, going round) change it, shown as a row of bars.
class VolumeCell : public p5::DetailCell {
public:
    VolumeCell() {
        setText("Volume");
        detail_->setMarginLeft(16 + kBars * kStep + 6);
        registerAction("Quieter", brls::BUTTON_NAV_LEFT, [this](brls::View*) { change(-10); return true; }, false, true);
        registerAction("Louder", brls::BUTTON_NAV_RIGHT, [this](brls::View*) { change(+10); return true; }, false, true);
        // A (or a tap) goes round the levels; the bar shows ◀ ▶, which say more.
        registerAction("", brls::BUTTON_A, [this](brls::View*) {
            change(AppState::get().settings().musicVolume >= 100 ? -100 : 10);
            return true;
        }, true);
        refresh();
    }

    void draw(NVGcontext* vg, float x, float y, float width, float height, brls::Style style, brls::FrameContext* ctx) override {
        p5::DetailCell::draw(vg, x, y, width, height, style, ctx);
        const int on = AppState::get().settings().musicVolume / 10;
        const bool ink = AppState::get().look().strikeRows && isFocused();  // on a white slip
        const float right = detail_->getX() - 12 + pop(), base = y + height / 2 + 10;
        for (int i = 0; i < kBars; ++i) {
            float bh = 9 + i * 1.7f, bx = right - (kBars - i) * kStep;
            NVGcolor c = ink ? (i < on ? p5::red() : p5::shade(0.18f)) : i < on ? (isFocused() ? p5::white() : p5::red()) : (isFocused() ? p5::shade(0.35f) : p5::withAlpha(p5::white(), 0.16f));
            p5::slant(vg, bx, base - bh, kStep - 5, bh, 3, c);
        }
    }

private:
    static constexpr int kBars = 10;
    static constexpr float kStep = 15;

    void change(int delta) {
        auto& v = AppState::get().settings().musicVolume;
        int before = v;
        v = std::clamp(v + delta, 0, 100);
        if (v == before) return;
        music::setVolume(v);
        AppState::get().saveSettings();
        refresh();
    }
    void refresh() {
        int v = AppState::get().settings().musicVolume;
        setDetailText(v == 0 ? "MUTED" : std::to_string(v) + "%");
    }
};

std::string languageName(const std::string& folder) {
    if (folder == "ES") return "Spanish";
    if (folder == "FR") return "French";
    if (folder == "IT") return "Italian";
    if (folder == "DE") return "German";
    return "English";
}

std::string languageChoiceText(const std::string& choice) {
    if (choice == "auto" || choice.empty()) return "AUTOMATIC · " + mm::toUpper(languageName(platform::consoleGameLanguage()));
    return mm::toUpper(languageName(choice));
}

std::string modeName(mm::DeployMode m) {
    return m == mm::DeployMode::P5rcbt ? "p5rcbt (Skyline plugin)" : "PATCH1.CPK (no plugin)";
}

}  // namespace

SettingsPage::SettingsPage() : brls::Box(brls::Axis::COLUMN) {
    setGrow(1);
    const bool index = AppState::get().look().sectionIndex;
    if (index) setAxis(brls::Axis::ROW);
    else setPadding(0, 24, 0, 24);
    auto* content = ui::rows();
    if (index) content->setPadding(6, 62, 24, 62);
    else content->setPadding(18, 60, 24, 34);
    auto* scroll = new brls::ScrollingFrame();
    scroll->setGrow(1);
    scroll->setScrollingBehavior(brls::ScrollingBehavior::CENTERED);
    scroll->setContentView(content);
    brls::Box* panel = index ? ui::vbox() : new p5::Panel();
    panel->setGrow(1);
    panel->addView(scroll);
    addView(panel);
    scroll_ = scroll;

    auto section = [this, content](const std::string& title) {
        auto* h = new p5::Heading(mm::toUpper(title));
        content->addView(h);
        sections_.push_back({mm::toUpper(title.substr(0, title.find(" · "))), h});
        return h;
    };
    auto note = [content](const std::string& text, NVGcolor color = ui::muted()) {
        auto* l = ui::label(text, 14, color, false);
        l->setMargins(2, 20, 6, 20);
        content->addView(l);
        return l;
    };

    auto& st = AppState::get();
    const auto game = st.game();
    const auto& snap = st.snapshot();
    const auto mode = snap.modes.count(game) ? snap.modes.at(game) : mm::DeployMode::Patch1;
    const auto build = snap.builds.count(game) ? snap.builds.at(game) : mm::BuildStatus{};
    const auto& gameName = mm::gameInfo(game).displayName;

    // ---------------------------------------------------------------- the menu's design
    section("Menu design · " + std::string(gameName));
    auto* design = new p5::DetailCell();
    design->setText("Menu design");
    design->setDetailText(mm::toUpper(std::string(st.design().name)));
    design->registerClickAction([this](brls::View*) {
        pickDesign();
        return true;
    });
    design->updateActionHint(brls::BUTTON_A, "Change");
    content->addView(design);
    note("Every design has the same pages and features. Change between them whenever you want: it's done at once, and the "
         "app remembers it for each game.");

    // ---------------------------------------------------------------- the app's own updates
    if (!platform::selfNro().empty()) {
        section("Compendium updates");
        auto* check = new p5::DetailCell();
        updateCell_ = check;
        check->setText("Update Compendium");
        auto known = st.availableUpdate();
        check->setDetailText(known ? "VERSION " + known->version + " IS OUT" : "YOU HAVE " APP_VERSION);
        if (known) check->setDetailTextColor(p5::white());
        check->registerClickAction([this](brls::View*) {
            if (auto r = AppState::get().availableUpdate()) {
                offerUpdate(*r);
                return true;
            }
            updateCell_->setDetailText("CHECKING…");
            auto alive = alive_;
            AppState::get().checkForUpdate([this, alive](std::optional<mm::selfupdate::Release> r, const std::string& error) {
                if (!*alive) return;
                if (!error.empty()) {
                    updateCell_->setDetailText("COULDN'T CHECK");
                    p5::notify("Couldn't reach GitHub: " + error);
                } else if (!r) {
                    updateCell_->setDetailText("UP TO DATE (" APP_VERSION ")");
                    p5::notify("You have the newest version, " APP_VERSION ".");
                } else {
                    updateCell_->setDetailText("VERSION " + r->version + " IS OUT");
                    offerUpdate(*r);
                }
            });
            return true;
        });
        content->addView(check);
        auto* autoCheck = new p5::BoolCell();
        autoCheck->init("Look for updates when the app opens", st.settings().checkUpdates, [](bool on) {
            AppState::get().settings().checkUpdates = on;
            AppState::get().saveSettings();
        });
        content->addView(autoCheck);
        note("New versions come from the app's GitHub releases. The app checks the download against the release before "
             "replacing itself, and keeps your mods and settings.");
    }

    // ---------------------------------------------------------------- music
    section("Music · " + std::string(gameName));
    auto* musicOn = new p5::BoolCell();
    musicOn->init("Background music", st.settings().music, [](bool on) {
        AppState::get().settings().music = on;
        AppState::get().saveSettings();
        music::setEnabled(on);
    });
    content->addView(musicOn);
    content->addView(new VolumeCell());
    auto* song = new p5::DetailCell();
    songCell_ = song;
    song->setText("Next song");
    song->registerClickAction([](brls::View*) {
        if (!AppState::get().settings().music) p5::notify("The music is off: turn it on above.");
        else if (!music::now().playing) p5::notify("No songs are playing. Put your songs in " + music::folderName(AppState::get().game()) + ".");
        else music::next();
        return true;
    });
    song->updateActionHint(brls::BUTTON_A, "Skip");
    content->addView(song);
    auto refreshSong = [this] {
        auto& st = AppState::get();
        auto n = music::now();
        std::string text = !st.settings().music ? "MUSIC OFF"
                           : n.playing          ? mm::toUpper(n.track.title)
                           : music::songCount() ? "…"
                                                : "NO SONGS YET";
        if (text.size() > 34) text = text.substr(0, 32) + "…";
        songCell_->setDetailText(text);
    };
    refreshSong();
    auto* songs = new p5::DetailCell();
    songs->setText("Read the songs folder again");
    auto countText = [](size_t n) { return n == 1 ? std::string("1 SONG") : std::to_string(n) + " SONGS"; };
    songs->setDetailText(countText(music::songCount()));
    // The count changes when songs arrive from MEGA too.
    songTimer_.setCallback([this, refreshSong, songs, countText, last = music::songCount()]() mutable {
        refreshSong();
        refreshMega();
        if (music::songCount() != last) songs->setDetailText(countText(last = music::songCount()));
    });
    songTimer_.start(500);
    songs->registerClickAction([songs, countText, game, alive = alive_](brls::View*) {
        songs->setDetailText("READING…");
        music::enter(game, [songs, countText, game, alive](size_t n) {
            if (*alive) songs->setDetailText(countText(n));
            if (n == 0)
                p5::notify("No songs in " + music::folderName(game) + " yet. Copy MP3, OGG, FLAC or WAV files there.");
            else if (!AppState::get().settings().music)
                p5::notify("Found " + countText(n) + ". Turn the music on to hear them.");
            else
                p5::notify("Found " + countText(n) + ". They play in a new order, starting now.");
        });
        return true;
    });
    songs->updateActionHint(brls::BUTTON_A, "Read again");
    content->addView(songs);
    note("Your own songs play while you use the app, in a new random order every time you open it. Put MP3, OGG, FLAC "
         "or WAV files in " + music::folderName(game) + " on the SD card, or pick a folder of yours on MEGA below. No "
         "music comes with the app.");

    // ---------------------------------------------------------------- songs from MEGA
    megaCell_ = new p5::DetailCell();
    megaCell_->setText("MEGA folder");
    megaCell_->registerClickAction([this](brls::View*) {
        if (!megamusic::connected()) {
            askMegaLink();
            return true;
        }
        auto* dialog = new p5::Dialog("Connected to the MEGA folder \"" + megamusic::folderName() +
                                          "\". The app only reads it: it never uploads, changes or deletes anything there.",
                                      "MEGA");
        dialog->addButton("Look for new songs", [this] {
            megamusic::refresh();
            refreshMega();
        });
        dialog->addButton("Disconnect", [this] {
            auto* confirm = new p5::Dialog("Disconnect the MEGA folder? The link is deleted from this console. The folders "
                                           "you picked are kept, for when you connect it again.",
                                           "MEGA");
            confirm->addButton("Disconnect, keep the songs", [this] {
                megamusic::disconnect(false);
                refreshMega();
                p5::notify("MEGA folder disconnected");
            });
            confirm->addButton("Disconnect and delete the songs", [this] {
                megamusic::disconnect(true);
                refreshMega();
                music::enter(AppState::get().game());
                p5::notify("MEGA folder disconnected, its songs deleted");
            });
            confirm->addButton("Cancel", [] {});
            confirm->open();
        });
        dialog->addButton("Cancel", [] {});
        dialog->open();
        return true;
    });
    content->addView(megaCell_);
    megaSections_.clear();
    std::vector<megamusic::Section> later;
    for (const auto& sec : megamusic::sections()) {
        if (!sec.supported && st.look().groupLaterGames) {
            later.push_back(sec);
            continue;
        }
        auto* cell = new p5::DetailCell();
        cell->setText("Songs from MEGA · " + sec.name + (sec.supported ? "" : " (later)"));
        auto key = sec.key, name = sec.name;
        cell->registerClickAction([this, key, name](brls::View*) {
            if (!megamusic::connected()) askMegaLink();
            else pickMegaFolder(key, name);
            return true;
        });
        content->addView(cell);
        megaSections_.push_back({sec.key, cell});
    }
    // The games the app will support later, in one row: their folders can be picked already.
    if (!later.empty()) {
        megaLaterCell_ = new p5::DetailCell();
        megaLaterCell_->setText("Songs from MEGA · games coming later");
        megaLater_ = later;
        megaLaterCell_->registerClickAction([this](brls::View*) {
            if (!megamusic::connected()) {
                askMegaLink();
                return true;
            }
            auto* dialog = new p5::Dialog("Pick a folder now for a game the app will support later: its songs play once it does.",
                                          "MEGA");
            for (const auto& sec : megaLater_) {
                std::string picked = !megamusic::hasAssignment(sec.key) ? "" : " (picked)";
                auto key = sec.key, name = sec.name;
                dialog->addButton(sec.name + picked, [this, key, name] { pickMegaFolder(key, name); });
            }
            dialog->addButton("Cancel", [] {});
            dialog->open();
            return true;
        });
        content->addView(megaLaterCell_);
    }
    megaSongsCell_ = new p5::DetailCell();
    megaSongsCell_->setText("Delete the songs downloaded from MEGA");
    megaSongsCell_->registerClickAction([this](brls::View*) {
        auto* dialog = new p5::Dialog("Delete the songs downloaded from MEGA (" + formatSize(megamusic::downloadedBytes()) +
                                          ")? They stay in your MEGA folder; the app downloads them again while a folder "
                                          "is picked.",
                                      "MEGA");
        dialog->addButton("Delete", [this] {
            megamusic::deleteDownloaded();
            refreshMega();
            music::enter(AppState::get().game());
        });
        dialog->addButton("Cancel", [] {});
        dialog->open();
        return true;
    });
    content->addView(megaSongsCell_);
    megaStatus_ = note("");
    note("Compendium NX's folder plays in every section that has no folder of its own; a section's songs on the SD card "
         "play too. The folders of games the app doesn't support yet are kept for when it does.");
    refreshMega();

    // ---------------------------------------------------------------- how mods are loaded
    section("How mods reach the game · " + std::string(gameName));
    auto* modeCell = new p5::DetailCell();
    modeCell->setText("Load mods with");
    modeCell->setDetailText(modeName(mode));
    modeCell->registerClickAction([this, modeCell, game](brls::View*) {
        const auto& modes = AppState::get().snapshot().modes;
        auto current = modes.count(game) ? modes.at(game) : mm::DeployMode::Patch1;
        auto next = current == mm::DeployMode::Patch1 ? mm::DeployMode::P5rcbt : mm::DeployMode::Patch1;
        std::string text = next == mm::DeployMode::P5rcbt
                               ? "Load mods with p5rcbt? Your mods are packed into p5r/bind/Compendium.cpk, which the p5rcbt "
                                 "plugin adds to the game's files, and the game's own PATCH1.CPK stays as it is.\n\n"
                                 "p5rcbt (a Skyline plugin) has to be installed (below) and only works with game version " +
                                     std::string(mm::p5rcbt::kRequiredGameVersion) + "."
                               : "Load mods with PATCH1.CPK? Your mods are packed into the game's PATCH1.CPK (in "
                                 "atmosphere/contents), which Atmosphère loads by itself. Works on any game version, no plugin needed.";
        auto* dialog = new p5::Dialog(text);
        dialog->addButton("Cancel", [] {});
        dialog->addButton("Switch", [this, modeCell, next, game] {
            runJob(modeCell, "Moving your mods…",
                   [next, game](mm::Library& lib, auto progress) {
                       lib.setMode(game, next, [progress](uint64_t d, uint64_t t, const std::string&) { progress(d, t); });
                   },
                   "Mods now load with " + modeName(next), [modeCell, next] { modeCell->setDetailText(modeName(next)); });
        });
        dialog->open();
        return true;
    });
    content->addView(modeCell);

    auto* langCell = new p5::DetailCell();
    langCell->setText("Game language");
    langCell->setDetailText(languageChoiceText(st.settings().gameLanguage));
    langCell->registerClickAction([this, langCell](brls::View*) {
        auto* dialog = new p5::Dialog(
            "Which language does Persona 5 Royal run in? It follows the console's language.\n\nMost mods only bring "
            "English files, which the game doesn't read in another language. The app also puts them where the game "
            "looks in yours, so they work there too, with the game's own text in your language wherever the mod "
            "didn't change it.",
            "GAME LANGUAGE");
        for (const char* choice : {"auto", "EN", "ES", "FR", "IT", "DE"}) {
            std::string c = choice;
            std::string label = c == "auto" ? "Automatic (the console's: " + languageName(platform::consoleGameLanguage()) + ")"
                                            : languageName(c);
            dialog->addButton(label, [this, langCell, c] {
                auto& st = AppState::get();
                st.settings().gameLanguage = c;
                st.saveSettings();
                auto lang = st.gameLanguage();
                mm::log::info("mods are now built for the game in " + lang);
                runJob(langCell, "Building your mods for the game in " + languageName(lang) + "…",
                       [lang](mm::Library& lib, auto progress) {
                           lib.setGameLanguage(mm::Game::P5R, lang);
                           lib.apply([progress](uint64_t d, uint64_t t, const std::string&) { progress(d, t); });
                       },
                       "Mods are built for the game in " + languageName(lang),
                       [langCell, c] { langCell->setDetailText(languageChoiceText(c)); });
            });
        }
        dialog->open();
        return true;
    });
    content->addView(langCell);
    auto* copies = new p5::BoolCell();
    copies->init("Use mods made for other languages", st.settings().languageCopies, [this, copies](bool on) {
        auto& st = AppState::get();
        st.settings().languageCopies = on;
        st.saveSettings();
        runJob(copies, on ? "Adding mods made for other languages…" : "Taking out the copies of mods made for other languages…",
               [on](mm::Library& lib, auto progress) {
                   lib.setLanguageCopies(mm::Game::P5R, on);
                   lib.apply([progress](uint64_t d, uint64_t t, const std::string&) { progress(d, t); });
               },
               on ? "Mods made for other languages are used too" : "Mods are used only in the languages they were made for");
    });
    content->addView(copies);
    note("Most mods only bring English files. With this on, they also work with the game in your language: text, "
         "names and sprites they didn't change are the game's own in yours, so only what a mod wrote shows in "
         "English. A font made for English is used only if the game's fonts for both languages are the same.");
    if (build.waitingForGameFiles)
        note(std::string(ui::icon::info) + "  Some of your mods need files of the game the app hasn't read yet to be "
                                           "adapted (tables, containers, text in your language). Open the app from "
                                           "the game once and it finishes them: see \"The game's own files\" below.",
             ui::accent());

    if (!build.target.empty())
        note("Built: " + build.target + " · " + std::to_string(build.files) + " files · " + formatSize(build.bytes));
    else
        note("Nothing built yet: turn on a mod in My mods.");
    if (mode == mm::DeployMode::P5rcbt && !snap.p5rcbtInstalled)
        note(std::string(ui::icon::warning) + "  p5rcbt isn't installed, so the game won't load these mods. Install it below.", ui::warn());
    if (mode == mm::DeployMode::P5rcbt && !st.gameVersion(game).empty() &&
        st.gameVersion(game) != mm::p5rcbt::kRequiredGameVersion)
        note(std::string(ui::icon::warning) + "  Your game is version " + st.gameVersion(game) + ", and p5rcbt only works with " +
                 mm::p5rcbt::kRequiredGameVersion + ": the game won't load mods this way. Switch to PATCH1.CPK (above), "
                 "which works on every version, or update the game.",
             ui::warn());

    // ---------------------------------------------------------------- the game's own files
    section("The game's own files");
    auto* origCell = new p5::DetailCell();
    origCell->setText("PATCH1.CPK and file list");
    origCell->setDetailText(st.originalsStatus());
    origCell->registerClickAction([](brls::View*) {
        auto* dialog = new p5::Dialog(
            "When it builds PATCH1.CPK, the app keeps the files the game's own PATCH1.CPK has (like an intro movie), and "
            "it uses the game's file list to put files of mods that leave out their CPK folder in the right place. It "
            "also reads the game's tables and containers that mods change in parts (Aemulus' table patches, files that "
            "go inside a container), and keeps them for later.\n\n"
            "To let it read them, once (and again after a game update):\n\n" + AppState::gameFilesSteps());
        dialog->addButton("OK", [] {});
        dialog->open();
        return true;
    });
    content->addView(origCell);
    if (build.staleOriginals)
        note(std::string(ui::icon::warning) + "  They were read from version " + build.originalsVersion + ", and your game is " +
                 st.gameVersion(game) + " now, so they're left out of your PATCH1.CPK. Press A above to read them again.",
             ui::warn());
    else if (mode == mm::DeployMode::Patch1 && build.missingOriginals)
        note(std::string(ui::icon::info) + "  Your PATCH1.CPK is built without the game's own PATCH1 files. Press A above to see how "
                                           "to read them.",
             ui::accent());

    // ---------------------------------------------------------------- p5rcbt
    section("p5rcbt · Skyline plugin by Raytwo");
    note("Loads CPKs from p5r/bind/ next to the game's files, and adds a 60 FPS patch and the PC version's settings menu. "
         "Only for game version " + std::string(mm::p5rcbt::kRequiredGameVersion) + " (you have " +
         (st.gameVersion(game).empty() ? std::string("an unknown version") : st.gameVersion(game)) + ").");
    auto* install = new p5::DetailCell();
    install->setText(snap.p5rcbtInstalled ? "Update p5rcbt" : "Install p5rcbt");
    install->setDetailText("From GitHub");
    install->registerClickAction([this, install](brls::View*) {
        runJob(install, "Downloading p5rcbt…",
               [](mm::Library& lib, auto progress) { AppState::get().installP5rcbt(lib, progress); },
               "p5rcbt is installed. It shows in My mods, where you can turn it off.");
        return true;
    });
    content->addView(install);
    if (snap.p5rcbtInstalled) {
        auto cfg = mm::p5rcbt::readConfig(platform::sdRoot());
        auto save = [](std::function<void(mm::p5rcbt::Config&)> change) {
            auto c = mm::p5rcbt::readConfig(platform::sdRoot());
            change(c);
            try {
                mm::p5rcbt::writeConfig(platform::sdRoot(), c);
                p5::notify("Saved. It applies the next time the game starts.");
            } catch (const std::exception& e) {
                p5::notify(std::string("Couldn't save: ") + e.what());
            }
        };
        auto* fps = new p5::BoolCell();
        fps->init("60 FPS", cfg.uncapFramerate, [save](bool on) { save([on](auto& c) { c.uncapFramerate = on; }); });
        content->addView(fps);
        auto* pc = new p5::BoolCell();
        pc->init("PC version's settings menu", cfg.pcSettings, [save](bool on) { save([on](auto& c) { c.pcSettings = on; }); });
        content->addView(pc);
        auto* log = new p5::BoolCell();
        log->init("Log file loading (for mod makers)", cfg.logging, [save](bool on) { save([on](auto& c) { c.logging = on; }); });
        content->addView(log);
    }

    // NSFW: kept out of sight so children don't stumble on it. Holding L + R + minus for
    // 3 seconds on this page shows it until the app closes; every launch starts hidden.
    nsfwViews_.push_back(section("Browsing"));
    auto* nsfw = new p5::BoolCell();
    nsfw->init("Hide NSFW mods", AppState::get().settings().hideNsfw, [](bool on) { AppState::get().settings().hideNsfw = on; });
    content->addView(nsfw);
    nsfwViews_.push_back(nsfw);
    auto* nsfwNote = ui::label("Uses GameBanana's own content ratings: mods with nudity or sexual themes are hidden from Browse, "
                               "Search and links. Turns back on every time the app starts.",
                               14, ui::muted(), false);
    nsfwNote->setMargins(10, 4, 0, 4);
    content->addView(nsfwNote);
    nsfwViews_.push_back(nsfwNote);
    if (!AppState::get().settings().nsfwSettingRevealed) {
        for (auto* v : nsfwViews_) v->setVisibility(brls::Visibility::GONE);
        holdTimer_.setCallback([this] {
            auto held = [](brls::ControllerButton b) { return brls::Application::getControllerState().buttons[b] || debug::isHeld(b); };
            bool all = held(brls::BUTTON_LB) && held(brls::BUTTON_RB) && held(brls::BUTTON_BACK);
            heldMs_ = all ? heldMs_ + 100 : 0;
            if (heldMs_ >= 3000) revealNsfwSetting();
        });
        holdTimer_.start(100);
    }

    section("Background add-ons");
    auto modules = mm::listSysmodules(platform::sdRoot());
    if (modules.empty()) {
        auto* none = ui::label("No add-ons (sysmodules) found in atmosphere/contents.", 14, ui::muted(), false);
        none->setMargins(10, 4, 0, 4);
        content->addView(none);
    }
    for (const auto& m : modules) {
        auto* cell = new p5::BoolCell();
        cell->init(m.name, m.enabled, [id = m.titleId, name = m.name, needed = m.needed](bool on) {
            try {
                mm::setSysmoduleEnabled(platform::sdRoot(), id, on);
                if (!on && needed)
                    p5::notify(name + " is off. Some games may not start without it. Restart the Switch to apply.");
                else
                    p5::notify(name + (on ? " turned on" : " turned off") + ". Restart the Switch to apply.");
            } catch (const std::exception& e) {
                p5::notify("Couldn't change " + name + ": " + e.what());
            }
        });
        content->addView(cell);
        if (!m.about.empty() || m.needed) {
            auto* about = ui::label(m.about + (m.needed ? " · Needed to start some games" : ""), 14, ui::muted(), false);
            about->setMargins(10, 4, 4, 4);
            content->addView(about);
        }
    }
    auto* addonsNote = ui::label(
        "These start when the Switch boots, and changes apply after a restart.\n"
        "Game crashing with an Atmosphère error (Program ID 010041544D530000) when mods are on? That's usually "
        "not the mod: add-ons can use up the memory Atmosphère needs to load mods, or not match your Atmosphère "
        "version. Turn them off, restart and try the game. If it works, turn them back on one at a time "
        "(restarting each time) to find the one causing it.",
        14, ui::muted(), false);
    addonsNote->setMargins(10, 4, 0, 4);
    content->addView(addonsNote);

    section("Storage");
    auto* cache = new p5::DetailCell();
    auto cacheDirs = [] {
        auto& st = AppState::get();
        return dirSize(st.downloadsDir()) + dirSize(st.workDir());
    };
    cache->setText("Delete unfinished downloads");
    cache->setDetailText(formatSize(cacheDirs()));
    cache->registerClickAction([cache, cacheDirs, alive = alive_](brls::View*) {
        auto& st = AppState::get();
        if (st.fileJobRunning()) {
            p5::notify("Wait for the current install to finish");
            return true;
        }
        cache->setDetailText("Deleting…");
        st.runFileJob(
            [](mm::Library&) {
                mm::removeTree(AppState::get().downloadsDir());
                mm::removeTree(AppState::get().workDir());
            },
            [cache, cacheDirs, alive](const std::string&) {
                if (*alive) cache->setDetailText(formatSize(cacheDirs()));
                p5::notify("Leftover downloads deleted");
            });
        return true;
    });
    content->addView(cache);

    auto* rebuild = new p5::DetailCell();
    rebuild->setText("Build the game's mod files again");
    rebuild->setDetailText("Fixes missing or damaged files");
    rebuild->registerClickAction([this, rebuild, game](brls::View*) {
        runJob(rebuild, "Building again…",
               [game](mm::Library& lib, auto progress) {
                   lib.rebuild(game, [progress](uint64_t d, uint64_t t, const std::string&) { progress(d, t); });
               },
               "Mod files are up to date");
        return true;
    });
    content->addView(rebuild);

    auto* where = new p5::DetailCell();
    where->setText("Mod library folder");
    where->setDetailText("SD:/switch/Compendium");
    content->addView(where);
    note("If something goes wrong, send switch/Compendium/log.txt with your report: it lists what was installed and "
         "built, and any errors.");

    section("About");
    auto* about = ui::label(
        std::string(APP_TITLE) + " " + APP_VERSION + " by SantiBros: installs and manages mods for Persona games on Switch, "
        "starting with Persona 5 Royal. Mods come from GameBanana (Switch and PC pages), GitHub, links and the SD card, and "
        "are packed into CPK files on the console: no PC needed.\n"
        "Mods belong to their authors. They're only active while running Atmosphère; holding L while starting the game "
        "turns them off for that launch.\n"
        "Based on Patchwork by TheRomeoAlfa and SimpleModManager by nadrino. p5rcbt is by Raytwo. CPK and mod formats as "
        "documented by ShrineFox, Aemulus (TekkaGB), the CriPakTools/PyCriCodecs projects, CriFsV2Lib and the File "
        "Emulation Framework (Sewer56), and TGE's AtlusFileSystemLibrary and Amicitia; Aemulus' table patches and "
        "merging are ported from its rules. Songs from MEGA follow Steven ND's Need for Speed: Most Wanted port. Music "
        "decoded by miniaudio and stb_vorbis.\n"
        "Free software under the GNU GPL v3. Source code and third-party licenses: github.com/SantiBros/Compendium-NX",
        16, ui::muted(), false);
    about->setMargins(4, 4, 0, 4);
    content->addView(about);
    if (index) addIndex(content);
}

void SettingsPage::addIndex(brls::Box* content) {
    auto* column = new p5::IndexColumn();
    column->setWidth(316);
    column->setShrink(0);
    column->setPadding(14, 0, 0, 30);
    for (size_t i = 0; i < sections_.size(); ++i) {
        // The section's first row that can be selected; none in one that's hidden or only has text.
        brls::View* first = nullptr;
        brls::View* heading = sections_[i].second;
        brls::View* next = i + 1 < sections_.size() ? sections_[i + 1].second : nullptr;
        if (heading->getVisibility() == brls::Visibility::VISIBLE) {
            bool inside = false;
            for (auto* v : content->getChildren()) {
                if (v == next) break;
                if (inside && (first = v->getDefaultFocus())) break;
                inside = inside || v == heading;
            }
        }
        if (!first) continue;
        auto* item = new p5::IndexItem(sections_[i].first, [heading, next, content] {
            auto* f = brls::Application::getCurrentFocus();
            if (!f || f->getParent() != content) return false;
            return f->getY() >= heading->getY() && (!next || f->getY() < next->getY());
        });
        item->registerClickAction([first](brls::View*) {
            brls::Application::giveFocus(first);
            return true;
        });
        item->updateActionHint(brls::BUTTON_A, "Go there");
        ui::tappable(item, ui::Tap::Act);
        column->addView(item);
    }
    addView(column, 0);
}

SettingsPage::~SettingsPage() { *alive_ = false; }

// The rows first, also with the index before them.
brls::View* SettingsPage::getDefaultFocus() {
    if (scroll_->getParent()->getVisibility() == brls::Visibility::VISIBLE)
        if (auto* v = scroll_->getDefaultFocus()) return v;
    return brls::Box::getDefaultFocus();
}

void SettingsPage::offerUpdate(const mm::selfupdate::Release& r) {
    std::string text = "Compendium " + r.version + " is out (you have " APP_VERSION ").";
    if (!r.changes.empty()) {
        text += "\n\nWhat's new:";
        size_t shown = 0;
        for (const auto& c : r.changes) {
            if (++shown > 5) break;
            text += "\n• " + (c.size() > 160 ? c.substr(0, 157) + "…" : c);
        }
    }
    text += "\n\nUpdate now? It downloads " + (r.zipSize ? formatSize(r.zipSize) : std::string("the new version")) +
            ", and the app starts again when it's done. Your mods and settings stay.";
    auto* dialog = new p5::Dialog(text, "UPDATE");
    dialog->addButton("Update now", [this, r] { installUpdate(r); });
    dialog->addButton("Not now", [] {});
    dialog->addButton("Skip this version", [r] {
        AppState::get().settings().skippedUpdate = r.version;
        AppState::get().saveSettings();
    });
    dialog->open();
}

void SettingsPage::installUpdate(const mm::selfupdate::Release& r) {
    auto nro = platform::selfNro();
    runJob(updateCell_, "Downloading Compendium " + r.version + "…",
           [r, nro](mm::Library&, auto progress) {
               auto work = AppState::get().workDir() / "self-update";
               mm::selfupdate::install(AppState::get().http(), r, nro, work,
                                       [progress](uint64_t done, uint64_t total, const std::string&) {
                                           if (total) progress(done, total);
                                       });
           },
           "Compendium " + r.version + " is installed", [nro] {
               auto* dialog = new p5::Dialog("The new version is in place. Restart the app now to use it.", "UPDATE");
               dialog->addButton("Restart now", [nro] {
                   platform::relaunchAfterExit(nro);
                   brls::Application::quit();
               });
               dialog->addButton("Later", [] {});
               dialog->setCancelable(false);
               dialog->open();
           });
}

// The designs the game has, the one in use marked.
void SettingsPage::pickDesign() {
    auto& st = AppState::get();
    auto* dialog = new p5::Dialog("Which design should the " + std::string(mm::gameInfo(st.game()).displayName) + " menu have?",
                                  "DESIGN");
    for (const auto* d : mm::designsFor(st.game()))
        dialog->addButton(std::string(d->name) + (d == &st.design() ? " (in use)" : ""), [d] { AppState::get().setDesign(*d); });
    dialog->addButton("Cancel", [] {});
    dialog->open();
}

void SettingsPage::refreshMega() {
    if (!megaCell_) return;
    bool on = megamusic::connected();
    auto status = megamusic::status();
    auto name = megamusic::folderName();
    std::string top = on ? (name.empty() ? std::string("CONNECTED") : mm::toUpper(name)) : status.linkGone ? "CONNECT AGAIN" : "NOT CONNECTED";
    if (top.size() > 30) top = top.substr(0, 28) + "…";
    megaCell_->setDetailText(top);
    for (auto& [key, cell] : megaSections_) {
        std::string d = !megamusic::hasAssignment(key) ? "NONE"
                        : megamusic::assignment(key).empty() ? "THE WHOLE FOLDER"
                                                             : mm::toUpper(megamusic::assignment(key));
        if (d.size() > 30) d = "…" + d.substr(d.size() - 28);
        cell->setDetailText(d);
    }
    if (megaLaterCell_) {
        size_t picked = 0;
        for (const auto& sec : megaLater_) picked += megamusic::hasAssignment(sec.key);
        megaLaterCell_->setDetailText(picked ? std::to_string(picked) + " OF " + std::to_string(megaLater_.size()) + " PICKED"
                                             : std::to_string(megaLater_.size()) + " GAMES");
    }
    if (megaSongsCell_) megaSongsCell_->setDetailText(formatSize(megamusic::downloadedBytes()));
    if (megaStatus_) {
        std::string text = status.text;
        if (text.empty())
            text = on ? "Pick a folder for each section below." : "Not connected. Press A on \"MEGA folder\" to connect one.";
        megaStatus_->setText((status.problem ? std::string(ui::icon::warning) + "  " : std::string()) + text);
        megaStatus_->setTextColor(status.problem ? ui::warn() : ui::muted());
    }
}

void SettingsPage::askMegaLink() {
    auto* dialog = new p5::Dialog(
        "Play songs from a folder of yours on MEGA?\n\n"
        "Compendium uses the folder's link (in MEGA: the folder's menu, Share or Get link, then Copy link, which includes "
        "the key after #). With it the app can only see and download what's in that folder. It never signs in to your "
        "account, never asks for your password, and never uploads, changes, moves or deletes anything.\n\n"
        "The link is kept on this console, encrypted so it only opens here, and it's never written to the log. You can "
        "disconnect it here at any time, which deletes it.",
        "MEGA");
    dialog->addButton("Type the link here", [this] {
        auto alive = alive_;
        brls::Application::getImeManager()->openForText(
            [this, alive](std::string text) {
                if (!*alive) return;
                while (!text.empty() && text.back() == ' ') text.pop_back();
                if (text.empty()) return;
                megamusic::connect(text, [this, alive](const std::string& error) {
                    if (!*alive) return;
                    refreshMega();
                    if (!error.empty()) p5::notify(error);
                    else p5::notify("Connected. Now pick a folder for each section.");
                });
                refreshMega();
            },
            "MEGA folder link", "https://mega.nz/folder/…#…", 300);
    });
    dialog->addButton("Send it from my phone", [] {
        auto* how = new p5::Dialog(
            "On the Add mods page, choose \"Send a link from your phone\" and paste the MEGA folder link there, on a phone "
            "on the same Wi-Fi. Compendium sees it's a MEGA folder and asks if it's for the music.",
            "MEGA");
        how->addButton("OK", [] {});
        how->open();
    });
    dialog->addButton("Cancel", [] {});
    dialog->open();
}

void SettingsPage::pickMegaFolder(const std::string& key, const std::string& name) {
    auto list = megamusic::folders();
    if (list.empty()) {
        if (!megamusic::status().working) megamusic::refresh();  // not looked at yet, or it failed: look again
        p5::notify("Looking at the MEGA folder… Try again in a moment.");
        return;
    }
    auto* dialog = new p5::Dialog("Which folder's songs should play in " + name + "?", "MEGA");
    dialog->addButton("No MEGA folder", [this, key] {
        megamusic::assign(key, std::nullopt);
        refreshMega();
        music::enter(AppState::get().game());
    });
    const auto root = megamusic::folderName();
    for (const auto& f : list) {
        std::string label = (f.path.empty() ? "The whole folder (" + root + ")" : f.path) + " · " +
                            (f.songs == 1 ? std::string("1 song") : std::to_string(f.songs) + " songs") +
                            (f.songs ? ", " + formatSize(f.bytes) : std::string());
        auto path = f.path;
        auto songs = f.songs;
        auto bytes = f.bytes;
        dialog->addButton(label, [this, key, path, songs, bytes] {
            megamusic::assign(key, path);
            refreshMega();
            if (!songs) p5::notify("That folder has no songs (MP3, OGG, FLAC or WAV) yet");
            else p5::notify("Downloading " + std::to_string(songs) + (songs == 1 ? " song" : " songs") + " (" +
                            formatSize(bytes) + ") to the SD card…");
        });
    }
    dialog->open();
}

void SettingsPage::runJob(brls::View* cell, const std::string& status,
                          std::function<void(mm::Library&, std::function<void(uint64_t, uint64_t)>)> job, const std::string& doneText,
                          std::function<void()> onSuccess) {
    auto& st = AppState::get();
    if (st.installBusy()) {
        p5::notify("Wait for the current change to finish");
        return;
    }
    st.setInstallBusy(true);
    auto busy = ui::busyBox(status, "Please wait. Don't close the app or turn off the Switch until this finishes.",
                            "Please wait until the files are written");
    scroll_->getParent()->setVisibility(brls::Visibility::GONE);
    addView(busy.box);
    brls::Application::giveFocus(busy.box);
    auto alive = alive_;
    st.runFileJob(
        [busy, alive, job](mm::Library& lib) {
            job(lib, [busy, alive](uint64_t done, uint64_t total) mutable {
                brls::sync([busy, alive, done, total]() mutable {
                    if (!*alive || !total) return;
                    busy.bar->setVisibility(brls::Visibility::VISIBLE);
                    busy.bar->setProgress(float(done) / float(total));
                    busy.count->setText(formatSize(done) + " / " + formatSize(total));
                });
            });
        },
        [this, alive, cell, box = busy.box, doneText, onSuccess](const std::string& error) {
            AppState::get().setInstallBusy(false);
            if (!*alive) return;
            scroll_->getParent()->setVisibility(brls::Visibility::VISIBLE);
            brls::Application::giveFocus(cell);
            removeView(box);
            if (error.empty()) {
                if (onSuccess) onSuccess();
                p5::notify(doneText);
            } else {
                auto* dialog = new p5::Dialog("That didn't work: " + error);
                dialog->addButton("OK", [] {});
                dialog->open();
            }
        });
}

void SettingsPage::revealNsfwSetting() {
    holdTimer_.stop();
    AppState::get().settings().nsfwSettingRevealed = true;
    for (auto* v : nsfwViews_) v->setVisibility(brls::Visibility::VISIBLE);
    brls::Application::giveFocus(nsfwViews_[1]);
}

}  // namespace app
