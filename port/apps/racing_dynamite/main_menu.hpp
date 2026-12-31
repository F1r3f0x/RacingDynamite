#ifndef RD_APP_MAIN_MENU_HPP
#define RD_APP_MAIN_MENU_HPP

namespace rd::ui {
class UiHost;
}

namespace rd::app {

enum class MainMenuChoice {
    play_original,
    play_classic_3dfx,
    play_enhanced,
    track_editor,
    exit,
};

MainMenuChoice run_main_menu(rd::ui::UiHost& host, bool tfx_available = false);

} // namespace rd::app

#endif // RD_APP_MAIN_MENU_HPP
