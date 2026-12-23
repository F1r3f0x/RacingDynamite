#ifndef RD_APP_MAIN_MENU_HPP
#define RD_APP_MAIN_MENU_HPP

namespace rd::app {

enum class MainMenuChoice {
    play_original,
    play_enhanced,
    exit,
};

MainMenuChoice run_main_menu();

} // namespace rd::app

#endif // RD_APP_MAIN_MENU_HPP
