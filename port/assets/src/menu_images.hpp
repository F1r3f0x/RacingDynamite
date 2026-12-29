#pragma once

#include <rd/assets/asset_registry.hpp>
#include <rd/core/formats/images.hpp>
#include <rd/core/gfx/menu_widgets.h>

namespace rd::assets::detail {

struct Sheet {
    const char* path;
    int width, height;
};

// The registry and exporter use the same IDs, sizes and ordering. Offsets
// refer to decoded pixels, so the system sheet excludes its PIC header.
template<class Emit>
void each_menu_image(Emit emit) {
    constexpr Sheet logo{"BALTAZAR/DATA/IGN_LOGO.PIC", 173, 57};
    constexpr Sheet flags{"BALTAZAR/DATA/FLAGGOR.PIC", 61, 636};
    constexpr Sheet cars{"BALTAZAR/DATA/BILAR.PIC", 186, 671};
    constexpr Sheet tracks{"BALTAZAR/DATA/TRK_SPR.PIC", 115, 693};
    constexpr Sheet frame{"BALTAZAR/DATA/CAR_SEL.PIC", 255, 74};
    constexpr Sheet system{"N_SYSGFX.PIC", 256, 412};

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
}

} // namespace rd::assets::detail
