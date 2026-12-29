#pragma once

#include <SDL3/SDL.h>
#include <chrono>
#include <future>
#include <memory>
#include <optional>
#include <string>

namespace rd::launcher {

struct DialogResult {
    std::string selected_path;
    std::string error;
};

// SDL may report a failure inline, or finish on another thread after the
// launcher has closed. The callback owns the promise and no UI state.
class BrowseDialog {
    using Response = std::promise<DialogResult>;
    std::future<DialogResult> pending_;

    static void SDLCALL complete(void* userdata, const char* const* files, int) {
        std::unique_ptr<Response> response(static_cast<Response*>(userdata));
        DialogResult result;
        if (!files) result.error = SDL_GetError();
        else if (files[0]) result.selected_path = files[0];
        response->set_value(std::move(result));
    }

public:
    template<class Open>
    void open(Open show) {
        if (pending_.valid()) return;
        auto response = std::make_unique<Response>();
        pending_ = response->get_future();
        show(complete, response.release());
    }

    std::optional<DialogResult> poll() {
        if (!pending_.valid() ||
            pending_.wait_for(std::chrono::seconds(0)) != std::future_status::ready)
            return std::nullopt;
        return pending_.get();
    }
};

} // namespace rd::launcher
