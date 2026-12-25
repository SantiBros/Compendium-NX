#include <borealis.hpp>

#include <cstdlib>
#include <cstring>

#include "app_state.hpp"
#include "background_music.hpp"
#include "mega_music.hpp"
#include "debug_script.hpp"
#include "main_activity.hpp"
#include "p5.hpp"
#include "platform.hpp"

int main(int argc, char* argv[]) {
    for (int i = 1; i < argc; i++) {
        if (std::strcmp(argv[i], "-d") == 0) brls::Logger::setLogLevel(brls::LogLevel::LOG_DEBUG);
        if (std::strcmp(argv[i], "-v") == 0) brls::Application::enableDebuggingView(true);
    }

    if (!brls::Application::init()) {
        brls::Logger::error("Unable to init Borealis application");
        return EXIT_FAILURE;
    }
    brls::Application::createWindow(APP_TITLE);
    brls::Application::getPlatform()->setThemeVariant(brls::ThemeVariant::DARK);
    // Borealis' own widgets (scroll bars, the keyboard's text field, spinners) in the app's colors.
    auto& theme = brls::Theme::getDarkTheme();
    theme.addColor("brls/background", app::p5::black());
    theme.addColor("brls/clear", app::p5::black());
    theme.addColor("brls/accent", app::p5::red());
    theme.addColor("brls/click_pulse", app::p5::redGlow());
    theme.addColor("brls/highlight/background", nvgRGBA(0, 0, 0, 0));
    theme.addColor("brls/highlight/color1", app::p5::red());
    theme.addColor("brls/highlight/color2", app::p5::white());
    theme.addColor("brls/button/primary_enabled_background", app::p5::red());
    theme.addColor("brls/button/primary_enabled_text", app::p5::white());
    theme.addColor("brls/button/highlight_enabled_text", app::p5::white());
    theme.addColor("brls/spinner/bar_color", nvgRGBA(0xF5, 0xF5, 0xF2, 90));
    app::p5::loadFonts();
    brls::Application::setGlobalQuit(true);  // + quits

    app::platform::init(argc > 0 ? argv[0] : nullptr);
    app::AppState::get().init();
    app::music::init();
    app::megamusic::init();

    brls::Application::pushActivity(new app::MainActivity());
    app::debug::startScriptFromEnv();

    while (brls::Application::mainLoop()) app::debug::afterFrame();

    app::megamusic::shutdown();
    app::music::shutdown();
    app::AppState::get().shutdown();
    app::platform::exit();
    return EXIT_SUCCESS;
}
