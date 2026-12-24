#ifndef RD_ENHANCED_NETWORK_DIALOG_HPP
#define RD_ENHANCED_NETWORK_DIALOG_HPP

#include <rd/core/types.hpp>
#include <rd/ui/ignition_menu.hpp>

#include <string>
#include <string_view>

namespace rd::enhanced {

enum class NetworkDialogRow : int {
    role = 0,
    ip_address = 1,
    port = 2,
    connect = 3,
    cancel = 4,
    count = 5,
};

enum class NetworkDialogOutcome : u8 {
    pending = 0,
    host,
    join,
    cancelled,
};

enum class NetworkDialogInput : u8 {
    up,
    down,
    left,
    right,
    tab_next,
    tab_prev,
    confirm,
    cancel,
    backspace,
};

class NetworkDialogState {
  public:
    void open(std::string_view initial_endpoint, bool retry, bool default_join = false);
    void sync_ignition_menu(rd::ui::IgnitionMenuController& out) const;

    NetworkDialogOutcome handle_input(NetworkDialogInput input);
    void handle_char(char ch);
    void select_row(int row);

    int selected_row() const noexcept { return selected_; }
    bool is_join() const noexcept { return join_; }
    bool retry_warning() const noexcept { return retry_; }
    bool editing_text_field() const noexcept {
        return selected_ == static_cast<int>(NetworkDialogRow::ip_address) ||
               selected_ == static_cast<int>(NetworkDialogRow::port);
    }

    const std::string& ip_address() const noexcept { return ip_; }
    const std::string& port() const noexcept { return port_; }
    std::string endpoint() const { return ip_ + ":" + port_; }

  private:
    bool join_ = false;
    bool retry_ = false;
    int selected_ = static_cast<int>(NetworkDialogRow::ip_address);
    bool replace_on_next_char_ = true;
    std::string ip_ = "127.0.0.1";
    std::string port_ = "24700";
};

} // namespace rd::enhanced

#endif // RD_ENHANCED_NETWORK_DIALOG_HPP
