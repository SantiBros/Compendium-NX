#include "browse_page.hpp"

#include <algorithm>

#include "app_state.hpp"
#include "compat.hpp"
#include "install_flow.hpp"
#include "p5_views.hpp"
#include "ui.hpp"

namespace app {

using mm::gb::ModDetails;
using mm::gb::ModFile;

// ------------------------------------------------------------------ list row

class ModRow : public p5::Card {
public:
    ModRow() {
        setPadding(8, 14, 8, 20);
        setHeight(76);
        setMarginBottom(8);
        setMarginLeft(14);
        skew = 14;
        ui::tappable(this);

        thumb = new brls::Image();
        const auto& look = AppState::get().look();
        if (look.framedPictures) {
            thumb->setDimensions(104, 58);
            thumb->setCornerRadius(2);
            thumb->setBorderColor(p5::white());
            thumb->setBorderThickness(2);
        } else {
            thumb->setDimensions(96, 54);
            thumb->setCornerRadius(4);
        }
        thumb->setBackgroundColor(ui::thumbBg());
        thumb->setScalingType(brls::ImageScalingType::FILL);
        addView(thumb);

        // Fixed width: labels measured while the pane was re-laying out kept stale ellipses.
        auto* text = ui::vbox();
        text->setWidth(look.framedPictures ? 256 : 264);
        text->setMarginLeft(14);
        name = new p5::Text(p5::fontUi(), 22, ui::text());
        if (look.cutLongNames) name->setAutoAnimate(false);  // the whole name is in the preview; scrolling cut its first letters
        meta = ui::label("", 14, ui::muted());
        meta->setMarginTop(4);
        text->addView(name);
        text->addView(meta);
        addView(text);

        status = ui::label("", 22, ui::ok());
        status->setWidth(28);
        status->setMarginLeft(8);
        addView(status);
    }

    void onFocusGained() override {
        p5::Card::onFocusGained();
        if (onFocus) onFocus(row);
    }

    brls::Image* thumb;
    brls::Label* name;
    brls::Label* meta;
    brls::Label* status;
    int row = -1;
    int64_t modId = 0;
    std::string sourceKey;
    bool imageLoaded = false;
    std::function<void(int)> onFocus;
};

namespace {

const char* sortTitle(mm::gb::Sort s) {
    switch (s) {
        case mm::gb::Sort::MostDownloaded: return "Most downloaded";
        case mm::gb::Sort::MostLiked: return "Most liked";
        case mm::gb::Sort::Newest: return "Newest";
        case mm::gb::Sort::LatestUpdated: return "Recently updated";
    }
    return "";
}

mm::gb::Sort nextSort(mm::gb::Sort s) {
    switch (s) {
        case mm::gb::Sort::MostDownloaded: return mm::gb::Sort::MostLiked;
        case mm::gb::Sort::MostLiked: return mm::gb::Sort::Newest;
        case mm::gb::Sort::Newest: return mm::gb::Sort::LatestUpdated;
        case mm::gb::Sort::LatestUpdated: return mm::gb::Sort::MostDownloaded;
    }
    return mm::gb::Sort::MostDownloaded;
}

}  // namespace

// ------------------------------------------------------------------ page

BrowsePage::BrowsePage(bool searchMode) : brls::Box(brls::Axis::ROW), searchMode_(searchMode) {
    setGrow(1);

    // Left: list
    auto* left = ui::vbox();
    left->setWidth(500);
    left->setShrink(0);
    left->setPadding(6, 6, 0, 10);

    // Source switch (Browse only): Switch mods / PC mods, changed with L and R.
    if (!searchMode_) {
        tabs_ = ui::hbox();
        tabs_->setMargins(0, 18, 10, 14);
        const char* names[2] = {"SWITCH MODS", "PC MODS (ADAPTED)"};
        for (int i = 0; i < 2; ++i) {
            auto* chip = new p5::Chip(names[i]);
            chip->setMarginRight(10);
            chips_[i] = chip;
            chip->addGestureRecognizer(new brls::TapGestureRecognizer(chip, [this, i] {
                if (!AppState::get().installBusy()) setSource(i == 0 ? Source::Switch : Source::Pc);
            }));
            tabs_->addView(chip);
        }
        auto* hint = ui::label(p5::buttonGlyph(brls::BUTTON_LB) + " " + p5::buttonGlyph(brls::BUTTON_RB), 18, ui::muted());
        tabs_->addView(hint);
        left->addView(tabs_);
    }

    auto* header = ui::hbox();
    header->setMargins(0, 18, 10, 12);
    // The title takes the free space itself; a separate spacer left it measured too narrow.
    // Fixed widths: a label whose text changes after layout keeps its first measurement.
    title_ = new p5::Text(p5::fontLabel(), 28, ui::text());
    title_->setWidth(300);
    count_ = new p5::Text(p5::fontLabel(), 18, ui::muted());
    count_->setWidth(130);
    count_->setHorizontalAlign(brls::HorizontalAlign::RIGHT);
    header->addView(title_);
    header->addView(count_);
    left->addView(header);

    if (searchMode_) {
        // Above the results, so a new search is one press up (X does it from anywhere).
        newSearch_ = ui::focusRow();
        ui::tappable(newSearch_, ui::Tap::Act);
        newSearch_->setMargins(0, 34, 6, 6);
        newSearch_->addView(ui::label(ui::icon::search, 22, ui::accent()));
        auto* l = ui::label("New search", 17, ui::text());
        l->setMarginLeft(12);
        newSearch_->addView(l);
        newSearch_->registerClickAction([this](brls::View*) {
            openSearchKeyboard();
            return true;
        });
        newSearch_->setVisibility(brls::Visibility::GONE);
        left->addView(newSearch_);
    }

    listEmpty_ = ui::vbox();
    listEmpty_->setVisibility(brls::Visibility::GONE);
    listEmpty_->setPadding(0, 18, 0, 6);
    left->addView(listEmpty_);

    // A plain scrolling list: rows are appended as pages arrive, so loading more never
    // moves the user's position (Borealis' RecyclerFrame can only reload everything).
    list_ = ui::rows();
    list_->setPadding(6, 28, 6, AppState::get().look().listOnRight ? 38 : 6);  // room for the highlight; keeps rows clear of the scroll bar
    scroll_ = new brls::ScrollingFrame();
    scroll_->setGrow(1);
    scroll_->setScrollingBehavior(brls::ScrollingBehavior::CENTERED);  // keep the highlighted mod mid-screen
    scroll_->setContentView(list_);
    left->addView(scroll_);

    // Right: preview / install pane
    pane_ = new p5::Panel();
    pane_->setGrow(1);
    pane_->setPadding(24, 30, 20, 36);
    ui::addHalves(this, left, pane_);

    sink_ = new ui::FocusSink();
    addView(sink_);
    flow_ = makeFlow();

    // Page-wide actions (they show in the footer while anything inside has focus).
    if (!searchMode_) {
        registerAction("Source", brls::BUTTON_LB, [this](brls::View*) {
            if (flow_->active()) return false;
            setSource(Source::Switch);
            return true;
        });
        registerAction("Source", brls::BUTTON_RB, [this](brls::View*) {
            if (flow_->active()) return false;
            setSource(Source::Pc);
            return true;
        }, true);
        updateTabs();
    }
    if (!searchMode_)
        registerAction("Sort", brls::BUTTON_Y, [this](brls::View*) {
            if (searchMode_ || flow_->active()) return false;
            sort_ = nextSort(sort_);
            reload();
            return true;
        });
    registerAction("Search", brls::BUTTON_X, [this](brls::View*) {
        if (flow_->active()) return false;
        if (!searchMode_ && onSearch)
            brls::sync(onSearch);  // next frame: it replaces this page (results belong on Search)
        else
            openSearchKeyboard();
        return true;
    });

    libSub_ = AppState::get().libraryChanged()->subscribe([this] { refreshCells(); });

    if (searchMode_) {
        updateHeader();
        showEmptyState("Find mods by name, author or keyword, or type a mod number (the end of its GameBanana link).", "Search GameBanana");
    } else {
        reload();
    }
}

void BrowsePage::setSource(Source s) {
    if (s == source_) return;
    source_ = s;
    updateTabs();
    reload();
}

void BrowsePage::updateTabs() {
    if (!tabs_) return;
    for (int i = 0; i < 2; ++i) chips_[i]->setOn(static_cast<int>(source_) == i);
}

std::unique_ptr<InstallFlow> BrowsePage::makeFlow() {
    auto flow = std::make_unique<InstallFlow>(pane_, sink_);
    flow->onExit = [this] { backToPreview(); };
    return flow;
}

void BrowsePage::clearPane() {
    ui::parkFocusIfInside(pane_, sink_);
    *previewToken_ = false;  // late image/details callbacks for the old preview must not touch it
    pane_->clearViews();
}

// Shown when the list is empty (nothing found, nothing left after the NSFW filter, or an
// error): a message on the right and a focusable action on the left.
void BrowsePage::showEmptyState(const std::string& message, const std::string& action) {
    ui::parkFocusIfInside(listEmpty_, sink_);
    listEmpty_->clearViews();
    auto* row = ui::focusRow();
    ui::tappable(row, ui::Tap::Act);
    row->addView(ui::label(searchMode_ ? ui::icon::search : ui::icon::browse, 24, ui::accent()));
    auto* l = ui::label(action, 18, ui::text());
    l->setMarginLeft(12);
    row->addView(l);
    row->registerClickAction([this](brls::View*) {
        if (searchMode_)
            openSearchKeyboard();
        else
            reload();
        return true;
    });
    listEmpty_->addView(row);
    // Searches made before, to make again with A.
    const bool guide = searchMode_ && query_.empty() && AppState::get().look().searchGuide;
    if (guide && !AppState::get().settings().recentSearches.empty()) {
        auto* head = new p5::Text(p5::fontLabel(), 20, ui::muted());
        head->setText("RECENT SEARCHES");
        head->setMargins(14, 0, 8, 16);
        listEmpty_->addView(head);
        for (const auto& q : AppState::get().settings().recentSearches) {
            auto* r = ui::focusRow();
            ui::tappable(r, ui::Tap::Act);
            r->addView(ui::label(ui::icon::search, 20, ui::muted()));
            auto* ql = ui::label(q, 18, ui::text());
            ql->setMarginLeft(12);
            r->addView(ql);
            r->registerClickAction([this, q](brls::View*) {
                query_ = q;
                listEmpty_->setVisibility(brls::Visibility::GONE);
                reload();
                return true;
            });
            listEmpty_->addView(r);
        }
    }
    listEmpty_->setVisibility(brls::Visibility::VISIBLE);
    scroll_->setVisibility(brls::Visibility::GONE);
    clearPane();
    if (guide) {
        // How to search, on cards.
        auto* tips = ui::vbox();
        tips->setPadding(4, 22, 0, 6);
        auto* head = new p5::Heading("HOW TO SEARCH");
        head->setHeight(44);
        tips->addView(head);
        tips->addView(new p5::Note(ui::icon::search, "A word from the mod's name or its description: colorful, outfits, Joker, font…", p5::red()));
        tips->addView(new p5::Note(ui::icon::info, "An author's name finds their mods.", p5::red()));
        tips->addView(new p5::Note(ui::icon::file,
                                   "A mod's number (the end of its GameBanana link, as 408126 in gamebanana.com/mods/408126) "
                                   "opens that mod.",
                                   p5::red()));
        tips->addView(new p5::Note(ui::icon::pc,
                                   "L and R switch between Switch mods and PC mods, which the app adapts for the Switch when it "
                                   "installs them.",
                                   p5::red()));
        pane_->addView(tips);
    } else {
        pane_->addView(ui::label(message, 18, ui::muted(), false));
    }
    if (ui::focusInside(this) || ui::focusParked()) brls::Application::giveFocus(row);
}

BrowsePage::~BrowsePage() {
    *alive_ = false;
    if (previewDelay_) brls::cancelDelay(previewDelay_);
    AppState::get().libraryChanged()->unsubscribe(libSub_);
}

brls::View* BrowsePage::getDefaultFocus() {
    if (flow_->active()) return pane_->getDefaultFocus();
    if (listEmpty_->getVisibility() == brls::Visibility::VISIBLE) return listEmpty_->getDefaultFocus();
    return rowFocus();
}

brls::View* BrowsePage::rowFocus() {
    if (rows_.empty()) return listEmpty_->getVisibility() == brls::Visibility::VISIBLE ? listEmpty_->getDefaultFocus() : scroll_;
    int row = std::clamp(focusedRow_, 0, static_cast<int>(rows_.size()) - 1);
    return rows_[row];
}

void BrowsePage::updateHeader() {
    if (newSearch_) newSearch_->setVisibility(query_.empty() ? brls::Visibility::GONE : brls::Visibility::VISIBLE);
    if (searchMode_)
        title_->setText(query_.empty() ? "Search" : "Results for \"" + query_ + "\"");
    else
        title_->setText(std::string(source_ == Source::Pc ? "PC · " : "") + sortTitle(sort_));
    count_->setText(total_ ? formatCount(total_) + " mods" : "");
}

void BrowsePage::reload() {
    ui::parkFocusIfInside(this, sink_);  // the rows and the preview are about to go
    loading_ = false;                    // a reply for the old list is ignored (generation check)
    items_.clear();
    page_ = 0;
    total_ = 0;
    reachedEnd_ = false;
    focusedRow_ = -1;
    updateHeader();
    ++generation_;
    rows_.clear();
    list_->clearViews();
    scroll_->setContentOffsetY(0, false);
    loadMore();
}

namespace {
bool isModNumber(const std::string& q) {
    return !q.empty() && q.size() <= 9 && std::all_of(q.begin(), q.end(), [](unsigned char c) { return std::isdigit(c); });
}
}  // namespace

void BrowsePage::loadMore() {
    if (loading_ || reachedEnd_ || std::chrono::steady_clock::now() < retryAfter_) return;
    if (searchMode_ && query_.empty()) return;
    loading_ = true;
    int page = page_ + 1;
    auto game = AppState::get().game();
    auto sort = sort_;
    auto query = query_;
    bool search = searchMode_;
    bool hideNsfw = AppState::get().settings().hideNsfw;
    auto alive = alive_;
    int gen = generation_;
    if (items_.empty() && !flow_->active()) {
        clearPane();
        pane_->addView(new brls::ProgressSpinner());
    }
    int64_t gbGame = source_ == Source::Pc ? mm::gameInfo(game).gamebananaPcId : mm::gameInfo(game).gamebananaId;
    AppState::get().runNetwork([=, this] {
        mm::gb::Page result;
        size_t fetched = 0;  // mods on the page before hiding any
        std::string error;
        bool numberLookup = false;  // its errors already say what's wrong
        try {
            if (search && isModNumber(query)) {
                // A GameBanana mod number (the end of its link) goes straight to that mod.
                numberLookup = true;
                auto d = AppState::get().resolveLink("https://gamebanana.com/mods/" + query, game);
                result.mods.push_back(d.summary);
                result.totalCount = 1;
                result.isLast = true;
            } else {
                result = search ? AppState::get().gamebanana().search(gbGame, query, page)
                                : AppState::get().gamebanana().list(gbGame, sort, page, 30);
                fetched = result.mods.size();
            }
            if (!fetched) fetched = result.mods.size();
        } catch (const std::exception& e) {
            error = e.what();
        }
        brls::sync([=, this] {
            if (!*alive || gen != generation_) return;  // the list was reloaded meanwhile
            loading_ = false;
            if (!error.empty()) {
                if (items_.empty())
                    showEmptyState(numberLookup ? error
                                   : std::string("Couldn't reach GameBanana") +
                                         ". Check your internet connection.\n\n" + error,
                                   search ? "Search again" : "Try again");
                else
                    retryAfter_ = std::chrono::steady_clock::now() + std::chrono::seconds(5);  // retried on scroll
                return;
            }
            page_ = page;
            total_ = result.totalCount;
            reachedEnd_ = result.isLast || fetched == 0;
            bool wasEmpty = items_.empty();
            size_t firstNew = items_.size();
            for (const auto& m : result.mods)
                if (!(hideNsfw && m.nsfw)) items_.push_back(m);
            updateHeader();
            bool empty = items_.empty();
            if (empty && reachedEnd_) {
                showEmptyState(search ? "No mods found for \"" + query + "\"." : "No mods to show here.",
                               search ? "Search again" : "Reload");
                return;
            }
            scroll_->setVisibility(empty ? brls::Visibility::GONE : brls::Visibility::VISIBLE);
            listEmpty_->setVisibility(brls::Visibility::GONE);
            appendRows(firstNew);
            if (wasEmpty && !empty) {
                focusedRow_ = 0;
                showPreview(0);
                // Take focus only if it was in this page (or parked while it reloaded).
                if (ui::focusInside(this) || ui::focusParked()) brls::Application::giveFocus(rows_[0]);
            }
            // Short pages after filtering: keep going so the list fills up.
            if (!reachedEnd_ && items_.size() < 12) loadMore();
        });
    });
}

void BrowsePage::openSearchKeyboard() {
    auto alive = alive_;
    brls::Application::getImeManager()->openForText(
        [this, alive](std::string text) {
            if (!*alive) return;
            while (!text.empty() && text.back() == ' ') text.pop_back();
            if (text.empty()) return;
            searchMode_ = true;
            query_ = text;
            // Kept for the Search page: newest first, each once.
            auto& recent = AppState::get().settings().recentSearches;
            recent.erase(std::remove_if(recent.begin(), recent.end(), [&](const std::string& q) { return mm::iequals(q, text); }),
                         recent.end());
            recent.insert(recent.begin(), text);
            if (recent.size() > 6) recent.resize(6);
            AppState::get().saveSettings();
            listEmpty_->setVisibility(brls::Visibility::GONE);
            reload();
        },
        "Search mods", "Name, author, keyword or mod number", 48, query_);
}

void BrowsePage::appendRows(size_t from) {
    for (size_t i = from; i < items_.size(); ++i) {
        const auto& m = items_[i];
        auto* row = new ModRow();
        row->row = static_cast<int>(i);
        row->modId = m.id;
        row->sourceKey = m.sourceKey;
        row->name->setText(m.name);
        row->meta->setText(m.author + " · " + m.category);
        row->status->setText(AppState::get().snapshot().installedKeys.count(m.sourceKey) ? ui::icon::check : "");
        row->onFocus = [this](int r) { onRowFocused(r); };
        int index = static_cast<int>(i);
        row->registerClickAction([this, index](brls::View*) {
            onRowClicked(index);
            return true;
        });
        row->updateActionHint(brls::BUTTON_A, "Install");
        list_->addView(row);
        rows_.push_back(row);
    }
    updateThumbnails(std::max(focusedRow_, 0));
}

void BrowsePage::updateThumbnails(int around) {
    // Keep textures only for rows near the highlighted one; long lists would otherwise
    // fill the Switch's limited applet memory with thumbnails.
    auto alive = alive_;
    for (int i = 0; i < static_cast<int>(rows_.size()); ++i) {
        auto* row = rows_[i];
        bool near = i >= around - 12 && i <= around + 20;
        bool far = i < around - 50 || i > around + 60;
        if (near && !row->imageLoaded) {
            row->imageLoaded = true;
            int64_t id = row->modId;
            int gen = generation_;
            AppState::get().loadImage(row->thumb, items_[i].thumbnailUrl, [this, alive, gen, row, id] {
                return *alive && gen == generation_ && row->imageLoaded && row->modId == id;
            });
        } else if (far && row->imageLoaded) {
            row->imageLoaded = false;
            row->thumb->clear();
        }
    }
}

void BrowsePage::refreshCells() {
    const auto& installed = AppState::get().snapshot().installedKeys;
    for (auto* r : rows_) r->status->setText(installed.count(r->sourceKey) ? ui::icon::check : "");
}

void BrowsePage::onRowFocused(int row) {
    // Moving back into the list abandons an install that hasn't started working yet.
    if (flow_->active() && !flow_->busy()) {
        flow_->onExit = nullptr;
        flow_ = makeFlow();
        focusedRow_ = -1;
    }
    if (flow_->active() || row == focusedRow_) return;
    focusedRow_ = row;
    updateThumbnails(row);
    if (row >= static_cast<int>(items_.size()) - 8) loadMore();
    if (previewDelay_) brls::cancelDelay(previewDelay_);
    showPreview(row);
}

void BrowsePage::onRowClicked(int row) {
    if (flow_->active() || row < 0 || row >= rowCount()) return;
    auto summary = items_[row];
    *previewToken_ = false;
    if (auto d = AppState::get().cachedDetails(summary.sourceKey)) {
        flow_->showFilePicker(*d);
        return;
    }
    flow_->showLoading("Loading files…");
    auto alive = alive_;
    // Ignore the reply if the user moved on (another A press, or left this flow).
    int token = ++clickToken_;
    InstallFlow* flow = flow_.get();
    auto current = [this, alive, token, flow] { return *alive && token == clickToken_ && flow_.get() == flow && flow_->active(); };
    AppState::get().runNetwork([=, this] {
        try {
            auto d = AppState::get().fetchDetails(summary);
            brls::sync([=, this] {
                if (!current()) return;
                AppState::get().cacheDetails(d);
                flow_->showFilePicker(d);
            });
        } catch (const std::exception& e) {
            std::string err = e.what();
            brls::sync([=, this] {
                if (current()) flow_->showMessage("Couldn't load this mod", err, true);
            });
        }
    });
}

// ------------------------------------------------------------------ preview pane

void BrowsePage::backToPreview() {
    int row = focusedRow_;
    if (row >= 0 && row < rowCount()) {
        focusedRow_ = row;  // set before showPreview: the preview only fills in for the focused row
        showPreview(row);
    } else {
        clearPane();
    }
    ui::tryFocus(rowFocus());
}

void BrowsePage::showPreview(int row) {
    if (row < 0 || row >= rowCount()) return;
    const auto summary = items_[row];
    clearPane();
    auto token = std::make_shared<bool>(true);
    previewToken_ = token;

    // Everything scrolls together: move right into the pane to read the whole description.
    auto* content = ui::vbox();
    content->setPadding(0, 22, 20, 0);  // right: keep text clear of the scroll bar
    auto* scroll = new brls::ScrollingFrame();
    scroll->setGrow(1);
    scroll->setScrollingBehavior(brls::ScrollingBehavior::CENTERED);
    scroll->setContentView(content);
    pane_->addView(scroll);
    content->registerAction("Back to list", brls::BUTTON_B, [this](brls::View*) {
        ui::tryFocus(rowFocus());
        return true;
    });
    content->registerAction("Install", brls::BUTTON_A, [this](brls::View*) {
        onRowClicked(focusedRow_);
        return true;
    });

    auto* hero = new brls::Image();
    hero->setHeight(268);
    hero->setBackgroundColor(ui::thumbBg());
    hero->setScalingType(brls::ImageScalingType::FILL);
    hero->setClipsToBounds(true);
    auto* frame = new p5::Framed(hero);
    frame->setMargins(4, 10, 0, 6);
    content->addView(frame);
    auto alive = alive_;
    auto key = summary.sourceKey;
    // Only for this preview, while it's on screen (it may be rebuilt for the same mod).
    auto wanted = [alive, token] { return *alive && *token; };
    AppState::get().loadImage(hero, summary.thumbnailUrl, wanted);

    auto* titleRow = ui::hbox();
    titleRow->setMarginTop(16);
    titleRow->setMinHeight(38);
    auto* name = new p5::Text(p5::fontTitle(), 36, ui::text());
    name->setText(summary.name);
    name->setShrink(1);
    titleRow->addView(name);
    titleRow->addView(ui::grow());
    if (summary.sourceKey.rfind("gb:", 0) == 0) {  // other sources have no likes
        auto* likes = new p5::Text(p5::fontLabel(), 20, p5::red());
        likes->setText(std::string(ui::icon::heart) + " " + formatCount(summary.likes));
        likes->setShrink(0);
        likes->setMarginLeft(12);
        titleRow->addView(likes);
    }
    content->addView(titleRow);
    auto* meta = new p5::Text(p5::fontLabel(), 19, ui::muted());
    meta->setText("BY " + mm::toUpper(summary.author) + "  ·  " + mm::toUpper(summary.category));
    meta->setMarginTop(6);
    content->addView(meta);

    auto* body = ui::vbox();
    body->setMarginTop(14);
    body->addView(new brls::ProgressSpinner());
    content->addView(body);

    ModRow* listRow = row < static_cast<int>(rows_.size()) ? rows_[row] : nullptr;
    int gen = generation_;
    auto rowWanted = [this, alive, gen, listRow, key] { return *alive && gen == generation_ && listRow->sourceKey == key; };
    auto fill = [body, hero, wanted, key, listRow, rowWanted](const ModDetails& d) {
        if (!wanted()) return;
        body->clearViews();
        auto& st = AppState::get();
        auto game = st.game();
        const auto& installed = st.gameVersion(game);
        if (!d.screenshotUrls.empty()) st.loadImage(hero, d.screenshotUrls[0], wanted);
        (void)rowWanted;

        auto line = [body](const std::string& text, NVGcolor color) {
            auto* l = new p5::Text(p5::fontUi(), 19, color);
            l->setText(text);
            l->setMarginBottom(6);
            body->addView(l);
        };
        if (st.snapshot().installedKeys.count(key)) line(std::string(ui::icon::check) + "  Installed", ui::ok());
        if (d.summary.gameId && d.summary.gameId == mm::gameInfo(game).gamebananaPcId)
            line(std::string(ui::icon::pc) + "  A PC mod: its files are adapted for the Switch when installed", ui::accent());
        if (st.pendingFor(key)) line(std::string(ui::icon::file) + "  Downloaded, not installed yet: press A to finish", ui::accent());

        bool anyMatch = false;
        bool versionWordIsMod = modUsesVersionWord(d, game);
        for (const auto& f : d.files) {
            anyMatch |= noteFor(f, game, installed, versionWordIsMod).matches;
        }
        if (d.files.empty()) {
            line("No downloadable files", ui::warn());
        } else if (anyMatch) {
            line(std::string(ui::icon::check) + "  Has a file for your game" + (installed.empty() ? std::string() : " (v" + installed + ")"), ui::ok());
        } else {
            auto named = mm::mentionedGameVersions(d.descriptionHtml, game, true);
            if (!installed.empty() && mm::checkCompat(installed, named) == mm::Compat::Mismatch)
                line(std::string(ui::icon::warning) + "  Mentions game v" + named.front() + ", you have v" + installed, ui::warn());
        }
        if (AppState::get().look().factSlips) {
            // The mod's numbers, on slips.
            auto* stats = ui::hbox();
            stats->setMarginTop(4);
            stats->setMarginBottom(10);
            stats->addView(new p5::Tag(std::to_string(d.files.size()) + (d.files.size() == 1 ? " FILE" : " FILES"), p5::white(),
                                       p5::black()));
            if (key.rfind("gb:", 0) == 0)
                stats->addView(new p5::Tag(formatCount(d.downloads) + " DOWNLOADS", p5::withAlpha(p5::white(), 0.16f), p5::white()));
            if (auto when = d.summary.dateModified ? d.summary.dateModified : d.summary.dateAdded)
                stats->addView(new p5::Tag("UPDATED " + mm::toUpper(formatDate(when)), p5::withAlpha(p5::white(), 0.16f), p5::white()));
            body->addView(stats);
        } else {
            line(std::to_string(d.files.size()) + (d.files.size() == 1 ? " file" : " files") +
                     (key.rfind("gb:", 0) == 0 ? " · " + formatCount(d.downloads) + " downloads" : std::string()),
                 ui::muted());
        }

        // Full description, one focusable chunk per paragraph so it can be scrolled through.
        auto paras = paragraphs(stripHtml(d.descriptionHtml, 12000));
        if (paras.size() > 1) line(ui::readMoreHint(), ui::muted());
        for (size_t i = 0; i < paras.size(); ++i) {
            auto* chunk = ui::vbox();
            chunk->setFocusable(true);
            chunk->setHideHighlightBackground(true);
            chunk->setHighlightPadding(4);
            chunk->setMarginTop(i == 0 ? 10 : 8);
            chunk->addView(ui::label(paras[i], 16, p5::paper(), false));
            body->addView(chunk);
        }
    };

    if (auto d = AppState::get().cachedDetails(key)) {
        fill(*d);
        return;
    }
    // Debounce: only fetch if the user stays on this row for a moment.
    previewDelay_ = brls::delay(250, [this, alive, summary, fill, wanted] {
        // (the debounce: only fetch if the preview is still showing this mod)
        if (!*alive) return;
        previewDelay_ = 0;
        if (!wanted()) return;
        AppState::get().runNetwork([alive, summary, fill] {
            try {
                auto d = AppState::get().fetchDetails(summary);
                brls::sync([alive, d, fill] {
                    if (!*alive) return;
                    AppState::get().cacheDetails(d);
                    fill(d);
                });
            } catch (const std::exception& e) {
                brls::Logger::warning("details {} failed: {}", summary.sourceKey, e.what());
            }
        });
    });
}

}  // namespace app
