#pragma once

#include <borealis.hpp>

#include <functional>
#include <memory>
#include <string>
#include <vector>

#include "mega_music.hpp"
#include "p5_views.hpp"
#include "selfupdate.hpp"

namespace mm {
class Library;
}

namespace app {

class SettingsPage : public brls::Box {
public:
    SettingsPage();
    ~SettingsPage() override;
    brls::View* getDefaultFocus() override;

private:
    void revealNsfwSetting();
    // The MEGA rows of the music section: their texts follow what megamusic says.
    void refreshMega();
    void pickDesign();
    void askMegaLink();
    void pickMegaFolder(const std::string& sectionKey, const std::string& sectionName);
    void offerUpdate(const mm::selfupdate::Release& r);
    void installUpdate(const mm::selfupdate::Release& r);
    // Run a library job behind a "please wait" screen; `doneText` is notified on success.
    void runJob(brls::View* cell, const std::string& status, std::function<void(mm::Library&, std::function<void(uint64_t, uint64_t)>)> job,
                const std::string& doneText, std::function<void()> onSuccess = {});

    // Designs with a section index: the sections in a column on the left, made once the page's rows are in.
    void addIndex(brls::Box* content);
    std::vector<std::pair<std::string, brls::View*>> sections_;  // name, its heading

    brls::ScrollingFrame* scroll_ = nullptr;
    p5::DetailCell* updateCell_ = nullptr;
    p5::DetailCell* songCell_ = nullptr;  // "Next song", with the one playing
    brls::RepeatingTimer songTimer_;
    p5::DetailCell* megaCell_ = nullptr;
    std::vector<std::pair<std::string, p5::DetailCell*>> megaSections_;  // section key, its row
    p5::DetailCell* megaLaterCell_ = nullptr;  // the games coming later, in one row
    std::vector<megamusic::Section> megaLater_;
    p5::DetailCell* megaSongsCell_ = nullptr;
    brls::Label* megaStatus_ = nullptr;
    std::shared_ptr<bool> alive_ = std::make_shared<bool>(true);
    std::vector<brls::View*> nsfwViews_;  // hidden until L + R + minus is held
    brls::RepeatingTimer holdTimer_;
    int heldMs_ = 0;
};

}  // namespace app
