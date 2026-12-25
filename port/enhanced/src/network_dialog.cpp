#include <rd/enhanced/network_dialog.hpp>

#include <algorithm>

namespace rd::enhanced {

void NetworkDialogState::open(std::string_view initial_endpoint, bool retry, bool default_join) {
    join_ = default_join;
    retry_ = retry;
    selected_ = static_cast<int>(NetworkDialogRow::ip_address);
    replace_on_next_char_ = true;

    const std::size_t colon = initial_endpoint.find(':');
    if (colon != std::string_view::npos) {
        ip_.assign(initial_endpoint.substr(0, colon));
        port_.assign(initial_endpoint.substr(colon + 1));
    } else if (!initial_endpoint.empty()) {
        ip_.assign(initial_endpoint);
        port_ = "24700";
    } else {
        ip_ = "127.0.0.1";
        port_ = "24700";
    }
    if (ip_.empty()) ip_ = "127.0.0.1";
    if (port_.empty()) port_ = "24700";
}

void NetworkDialogState::select_row(int row) {
    constexpr int kCount = static_cast<int>(NetworkDialogRow::count);
    if (row < 0 || row >= kCount) return;
    if (row != selected_) {
        selected_ = row;
        replace_on_next_char_ = editing_text_field();
    }
}

NetworkDialogOutcome NetworkDialogState::handle_input(NetworkDialogInput input) {
    constexpr int kCount = static_cast<int>(NetworkDialogRow::count);
    auto move = [&](int delta) {
        selected_ = (selected_ + delta + kCount) % kCount;
        replace_on_next_char_ = editing_text_field();
    };

    switch (input) {
    case NetworkDialogInput::up:
    case NetworkDialogInput::tab_prev:
        move(-1);
        return NetworkDialogOutcome::pending;
    case NetworkDialogInput::down:
    case NetworkDialogInput::tab_next:
        move(+1);
        return NetworkDialogOutcome::pending;
    case NetworkDialogInput::left:
        if (selected_ == static_cast<int>(NetworkDialogRow::role)) {
            join_ = false;
        }
        return NetworkDialogOutcome::pending;
    case NetworkDialogInput::right:
        if (selected_ == static_cast<int>(NetworkDialogRow::role)) {
            join_ = true;
        }
        return NetworkDialogOutcome::pending;
    case NetworkDialogInput::backspace:
        if (selected_ == static_cast<int>(NetworkDialogRow::ip_address)) {
            if (!ip_.empty()) ip_.pop_back();
            replace_on_next_char_ = false;
        } else if (selected_ == static_cast<int>(NetworkDialogRow::port)) {
            if (!port_.empty()) port_.pop_back();
            replace_on_next_char_ = false;
        }
        return NetworkDialogOutcome::pending;
    case NetworkDialogInput::confirm:
        if (selected_ == static_cast<int>(NetworkDialogRow::role)) {
            join_ = !join_;
            return NetworkDialogOutcome::pending;
        }
        if (selected_ == static_cast<int>(NetworkDialogRow::cancel)) {
            return NetworkDialogOutcome::cancelled;
        }
        return join_ ? NetworkDialogOutcome::join : NetworkDialogOutcome::host;
    case NetworkDialogInput::cancel:
        return NetworkDialogOutcome::cancelled;
    }
    return NetworkDialogOutcome::pending;
}

void NetworkDialogState::handle_char(char ch) {
    if (selected_ == static_cast<int>(NetworkDialogRow::ip_address)) {
        const bool ok = (ch >= '0' && ch <= '9') || ch == '.';
        if (!ok) return;
        if (replace_on_next_char_) {
            ip_.clear();
            replace_on_next_char_ = false;
        }
        if (ip_.size() < 15u) ip_.push_back(ch);
    } else if (selected_ == static_cast<int>(NetworkDialogRow::port)) {
        const bool ok = (ch >= '0' && ch <= '9');
        if (!ok) return;
        if (replace_on_next_char_) {
            port_.clear();
            replace_on_next_char_ = false;
        }
        if (port_.size() < 5u) port_.push_back(ch);
    }
}

void NetworkDialogState::sync_ignition_menu(rd::ui::IgnitionMenuController& out) const {
    rd::ui::MenuPage page{};
    page.id = "network";
    page.title = "NETWORK GAME";
    page.footer_hint = "UP/DN: FIELD   LT/RT: HOST/JOIN   ENTER: OK   ESC: CANCEL";
    page.two_column = true;
    page.show_logo = true;

    rd::ui::MenuItem role{};
    role.id = "role";
    role.label = "SESSION MODE";
    role.tooltip = "CHOOSE WHETHER TO HOST OR JOIN A TCP RACE";
    role.kind = rd::ui::MenuItemKind::toggle;
    role.bool_value = join_;
    role.on_label = "JOIN";
    role.off_label = "HOST";

    rd::ui::MenuItem ip{};
    ip.id = "ip_address";
    ip.label = join_ ? "HOST IP" : "BIND IP";
    ip.tooltip = join_ ? "IPV4 ADDRESS OF THE HOST TO CONNECT TO"
                       : "LOCAL IPV4 INTERFACE TO LISTEN ON";
    ip.kind = rd::ui::MenuItemKind::text_field;
    ip.text_value = ip_;
    ip.placeholder = "127.0.0.1";
    ip.max_length = 15;
    ip.ipv4_filter = true;

    rd::ui::MenuItem port{};
    port.id = "port";
    port.label = "TCP PORT";
    port.tooltip = "TCP PORT NUMBER USED FOR MULTIPLAYER TRAFFIC";
    port.kind = rd::ui::MenuItemKind::text_field;
    port.text_value = port_;
    port.placeholder = "24700";
    port.max_length = 5;
    port.digits_only = true;

    rd::ui::MenuItem connect{};
    connect.id = "connect";
    connect.label = join_ ? "JOIN GAME" : "HOST GAME";
    connect.tooltip = join_ ? "CONNECT TO THE HOST AND ENTER THE LOBBY"
                            : "OPEN THE TCP LOBBY AND WAIT FOR PLAYERS";
    connect.kind = rd::ui::MenuItemKind::action;

    rd::ui::MenuItem cancel{};
    cancel.id = "cancel";
    cancel.label = "CANCEL";
    cancel.tooltip = "RETURN TO MULTIPLAYER MENU WITHOUT CONNECTING";
    cancel.kind = rd::ui::MenuItemKind::action;

    page.items = {std::move(role), std::move(ip), std::move(port), std::move(connect),
                  std::move(cancel)};
    out.set_pages({std::move(page)}, "network");
    out.select_index(selected_);
}

} // namespace rd::enhanced
