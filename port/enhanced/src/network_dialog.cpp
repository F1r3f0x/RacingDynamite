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

} // namespace rd::enhanced
