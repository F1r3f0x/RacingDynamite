#pragma once

#include <rd/assets/asset_registry.hpp>
#include <rd/core/formats/images.hpp>
#include <rd/core/gfx/menu_widgets.h>

namespace rd::assets::detail {

struct Sheet {
    const char* path;
    const char* palette;
    int width, height;
    bool opaque = false;
};

// The registry and exporter use the same IDs, sizes and ordering. Offsets
// refer to decoded pixels, so the system sheet excludes its PIC header.
template<class Emit>
void each_menu_image(Emit emit) {
    constexpr const char* kMenuPalette = "BALTAZAR/DATA/MENU.COL";
    constexpr Sheet logo{"BALTAZAR/DATA/IGN_LOGO.PIC", kMenuPalette, 173, 57, false};
    constexpr Sheet flags{"BALTAZAR/DATA/FLAGGOR.PIC", kMenuPalette, 61, 636, false};
    constexpr Sheet cars{"BALTAZAR/DATA/BILAR.PIC", kMenuPalette, 186, 671, false};
    constexpr Sheet tracks{"BALTAZAR/DATA/TRK_SPR.PIC", kMenuPalette, 115, 693, false};
    constexpr Sheet frame{"BALTAZAR/DATA/CAR_SEL.PIC", kMenuPalette, 255, 74, false};
    constexpr Sheet system{"N_SYSGFX.PIC", kMenuPalette, 256, 412, false};
    constexpr Sheet trophies{"POKAL.PIC", kMenuPalette, 207, 426, false};

    emit({"ui.logo", logo.width, logo.height}, logo, 0);
    for (int i = 0; i < 12; ++i)
        emit({"ui.flag." + std::to_string(i), 61, 53}, flags, i * 61 * 53);
    for (int i = 0; i < 11; ++i) {
        const auto car = rd_menu_image(0, i);
        emit({"ui.car_banner." + std::to_string(i), car.width, car.height}, cars, car.offset);
    }
    for (int i = 0; i < 7; ++i) {
        const auto card = rd_menu_image(1, i);
        emit({"ui.track_card." + std::to_string(i), card.width, card.height}, tracks, card.offset);
    }
    emit({"ui.car_select_frame", frame.width, frame.height}, frame, 0);
    for (int i = 0; i < 12; ++i)
        emit({"ui.lobby_car." + std::to_string(i), 51, 44}, system, i / 4 * 44 * 256 + i % 4 * 51);
    emit({"ui.credit_logo.0", 253, 58}, system, 0xfb4e - formats::kPicHeaderSize);
    emit({"ui.credit_logo.1", 126, 106}, system, 0x1354e - formats::kPicHeaderSize);
    emit({"ui.loading_emblem", 61, 58}, system, 0xc1e7 - formats::kPicHeaderSize);
    for (int i = 0; i < 6; ++i)
        emit({"ui.rank_badge." + std::to_string(i), 29, 24}, system, (80 + 24 * i) * 256 + 227);
    emit({"ui.credit_icon", 28, 25}, system, 204);
    emit({"ui.game_over", 153, 50}, system, 190 * 256);

    constexpr int trophy_top[] = {0, 103, 197, 333};
    constexpr int trophy_w[] = {61, 61, 69, 61};
    constexpr int trophy_h[] = {103, 94, 136, 93};
    for (int tier = 0; tier < 4; ++tier) {
        for (int place = 0; place < 3; ++place) {
            emit({"hud.trophy." + std::to_string(tier) + "." + std::to_string(place),
                  trophy_w[tier], trophy_h[tier]},
                 trophies, static_cast<std::size_t>(trophy_top[tier]) * 207u + place * trophy_w[tier]);
        }
    }

    constexpr Sheet loading_tracks[] = {
        {"LEVELS/CANADA/CANADA.PIC", "LEVELS/CANADA/CANADA.COL", 320, 200, true},
        {"LEVELS/USA/USA.PIC", "LEVELS/USA/USA.COL", 320, 200, true},
        {"LEVELS/CARIB/CARIB.PIC", "LEVELS/CARIB/CARIB.COL", 320, 200, true},
        {"LEVELS/BRAZIL/BRAZIL.PIC", "LEVELS/BRAZIL/BRAZIL.COL", 320, 200, true},
        {"LEVELS/AUSTRIA/AUSTRIA.PIC", "LEVELS/AUSTRIA/AUSTRIA.COL", 320, 200, true},
        {"LEVELS/ICELAND/ICELAND.PIC", "LEVELS/ICELAND/ICELAND.COL", 320, 200, true},
        {"LEVELS/JAPAN/JAPAN.PIC", "LEVELS/JAPAN/JAPAN.COL", 320, 200, true},
    };
    for (int i = 0; i < 7; ++i)
        emit({"loading.track." + std::to_string(i), 320, 200}, loading_tracks[i], 0);

    // Phase 4: In-race HUD artwork (54 sprites across 5 retail sheets; 128 total active images).
    constexpr Sheet hud_pan1{"H_PAN1.PIC", kMenuPalette, 256, 256, false};
    constexpr Sheet hud_pan2{"H_PAN2.PIC", kMenuPalette, 256, 320, false};
    constexpr Sheet hud_normal{"N_PANGFX.PIC", kMenuPalette, 227, 271, false};
    constexpr Sheet hud_signs{"H_SIGNS.PIC", kMenuPalette, 256, 256, false};
    constexpr Sheet hud_podium{"N_SYSG_2.PIC", kMenuPalette, 242, 172, false};

    emit({"hud.label.lap", 161, 24}, hud_pan1, 0);
    emit({"hud.label.time", 129, 24}, hud_pan1, 24u * 256u);
    emit({"hud.label.pos", 64, 24}, hud_pan1, 48u * 256u);
    emit({"hud.dial", 157, 130}, hud_pan1, 72u * 256u);
    emit({"hud.dial_hub", 29, 29}, hud_pan1, 202u * 256u);
    emit({"hud.boost_bezel", 45, 111}, hud_pan1, 88u * 256u + 161u);
    emit({"hud.turbo_icon.0", 45, 44}, hud_pan1, 161u);
    emit({"hud.turbo_icon.1", 45, 44}, hud_pan1, 44u * 256u + 161u);

    for (int i = 0; i < 9; ++i) {
        const std::size_t gx = static_cast<std::size_t>(i < 5 ? 45 * i : 45 * (i - 5));
        const std::size_t gy = static_cast<std::size_t>(i < 5 ? 56 : 132);
        emit({"hud.gear." + std::to_string(i), 45, 76}, hud_pan2, gy * 256u + gx);
    }
    emit({"hud.pursue.bar", 7, 300}, hud_pan2, 225u);

    for (int i = 0; i < 4; ++i) {
        emit({"hud.start_light." + std::to_string(i), 104, 33}, hud_normal,
             static_cast<std::size_t>(139 + 33 * i) * 227u + 123u);
    }
    emit({"hud.pursue.leader", 17, 12}, hud_normal, 0xbae4u - formats::kPicHeaderSize);
    for (int i = 0; i < 12; ++i) {
        const std::size_t row = static_cast<std::size_t>(i / 4);
        const std::size_t col = static_cast<std::size_t>(i % 4);
        emit({"hud.pursue.car." + std::to_string(i), 12, 17}, hud_normal,
             (0x7e98u - formats::kPicHeaderSize) + row * 12u + col * 0xf13u);
    }

    for (int i = 0; i < 16; ++i) {
        const std::size_t sx = static_cast<std::size_t>((i % 4) * 56);
        const std::size_t sy = static_cast<std::size_t>((i / 4) * 56);
        emit({"hud.sign." + std::to_string(i), 56, 56}, hud_signs, sy * 256u + sx);
    }

    constexpr std::size_t podium_offsets[] = {
        999u - formats::kPicHeaderSize,
        0x567eu - formats::kPicHeaderSize,
        0x56d7u - formats::kPicHeaderSize,
    };
    for (int i = 0; i < 3; ++i) {
        emit({"hud.podium_banner." + std::to_string(i), 89, 84}, hud_podium, podium_offsets[i]);
    }
}

} // namespace rd::assets::detail
