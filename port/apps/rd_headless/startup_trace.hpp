#pragma once

#include "headless_backend.hpp"
#include <iomanip>
#include <iostream>
#include <nlohmann/json.hpp>
#include <rd/core/engine.hpp>
#include <sstream>

namespace rd::headless {
inline int trace_startup(const std::filesystem::path& assets, std::istream& input, std::ostream& output) {
    using Json = nlohmann::json;
    const auto data = Json::parse(input, nullptr, false);
    if (!data.is_object() || !data.contains("clock_ms") || !data["clock_ms"].is_array() ||
        !data.contains("limit") || !data["limit"].is_number_unsigned())
        return 2;
    const auto limit = data["limit"].get<u64>();
    TocCdAudio cd;
    if (!cd.load_toc_json(assets / "toc.json")) return 1;
    FixedStepClock clock;
    PosixCaseInsensitiveVfs vfs(assets / "data");
    HeadlessInputSource keys;
    EngineContext ctx;
    ctx.services.clock = &clock;
    ctx.services.vfs = &vfs;
    ctx.services.input = &keys;
    ctx.services.cd_audio = &cd;
    Engine engine(ctx);
    u64 index = 0;
    engine.on_entry = [&](std::string_view name, u32 address) {
        if (index >= limit) return;
        auto row = Json::parse(ctx.to_trace_json(index++, name, clock.monotonic_ms()));
        std::ostringstream va;
        va << "0x" << std::hex << std::setw(8) << std::setfill('0') << address;
        row["bp_va"] = va.str();
        // The hardware recorder samples scalars and surface, not the portable menu tree.
        row.erase("menu");
        output << row.dump() << '\n';
    };
    if (!engine.init()) return 1;
    for (const auto& sample : data["clock_ms"]) {
        if (index >= limit) break;
        if (!sample.is_number_unsigned() || sample > UINT32_MAX || sample < clock.monotonic_ms()) return 2;
        clock.set_ms(sample.get<u32>());
        if (!engine.tick()) return 1;
    }
    engine.shutdown();
    return output && index == limit ? 0 : 1;
}
} // namespace rd::headless
