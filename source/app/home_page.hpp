#pragma once
// The main menu of designs that have one: the pages as big words, and what each has on the right.

#include <borealis.hpp>

#include <functional>
#include <string>
#include <vector>

namespace app {

class HomePage : public brls::Box {
public:
    struct Entry {
        std::string name, about;
    };
    HomePage(std::vector<Entry> entries, int selected, std::function<void(int)> onPick);
    brls::View* getDefaultFocus() override;
    void setNumbers(int on, int installed, int waiting) {
        on_ = on;
        installed_ = installed;
        waiting_ = waiting;
    }
    void setGame(const std::string& name, const std::string& version) {
        game_ = name;
        version_ = version;
    }
    void draw(NVGcontext* vg, float x, float y, float width, float height, brls::Style style, brls::FrameContext* ctx) override;

private:
    std::vector<Entry> entries_;
    std::vector<brls::View*> words_;
    int selected_;
    float selectedAt_;
    int on_ = 0, installed_ = 0, waiting_ = 0;
    std::string game_, version_;
};

}  // namespace app
