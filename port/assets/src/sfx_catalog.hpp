#pragma once

#include <rd/assets/asset_registry.hpp>

#include <array>

namespace rd::assets::detail {

// Exact inventory of the 131 retail SFX files under build/port-assets/data.
// Keep IDs, directories, filenames, slot indices, and default loop flags aligned with
// docs/asset_pack_architecture.md (Section 4.6).
inline constexpr std::array<SfxSpec, 131> kSfxCatalog = {{
    // Menu (4)
    {"audio.sfx.menu.0_sel", "BALTAZAR/DATA/SOUND/0_GRP0", "0_SEL.WAV", 0, false},
    {"audio.sfx.menu.1_flip", "BALTAZAR/DATA/SOUND/0_GRP0", "1_FLIP.WAV", 1, false},
    {"audio.sfx.menu.2_no", "BALTAZAR/DATA/SOUND/0_GRP0", "2_NO.WAV", 2, false},
    {"audio.sfx.menu.3_intro", "BALTAZAR/DATA/SOUND/0_GRP0", "3_INTRO.WAV", 3, false},

    // Cars (22)
    {"audio.sfx.cars.cooper.00_a", "CARS/COOPER/SOUND", "00_A.WAV", 0, true},
    {"audio.sfx.cars.cooper.01_a", "CARS/COOPER/SOUND", "01_A.WAV", 1, true},
    {"audio.sfx.cars.cop.00_a", "CARS/COP/SOUND", "00_A.PAT", 0, true},
    {"audio.sfx.cars.cop.01_a", "CARS/COP/SOUND", "01_A.PAT", 1, true},
    {"audio.sfx.cars.dodge.00_a", "CARS/DODGE/SOUND", "00_A.WAV", 0, true},
    {"audio.sfx.cars.dodge.01_a", "CARS/DODGE/SOUND", "01_A.WAV", 1, true},
    {"audio.sfx.cars.jeep.00_a", "CARS/JEEP/SOUND", "00_A.PAT", 0, true},
    {"audio.sfx.cars.jeep.01_a", "CARS/JEEP/SOUND", "01_A.PAT", 1, true},
    {"audio.sfx.cars.mustang.00_a", "CARS/MUSTANG/SOUND", "00_A.WAV", 0, true},
    {"audio.sfx.cars.mustang.01_a", "CARS/MUSTANG/SOUND", "01_A.WAV", 1, true},
    {"audio.sfx.cars.nascar.00_a", "CARS/NASCAR/SOUND", "00_A.WAV", 0, true},
    {"audio.sfx.cars.nascar.01_a", "CARS/NASCAR/SOUND", "01_A.WAV", 1, true},
    {"audio.sfx.cars.porsche.00_a", "CARS/PORSCHE/SOUND", "00_A.WAV", 0, true},
    {"audio.sfx.cars.porsche.01_a", "CARS/PORSCHE/SOUND", "01_A.WAV", 1, true},
    {"audio.sfx.cars.school.00_a", "CARS/SCHOOL/SOUND", "00_A.PAT", 0, true},
    {"audio.sfx.cars.school.01_a", "CARS/SCHOOL/SOUND", "01_A.PAT", 1, true},
    {"audio.sfx.cars.truck.00_a", "CARS/TRUCK/SOUND", "00_A.PAT", 0, true},
    {"audio.sfx.cars.truck.01_a", "CARS/TRUCK/SOUND", "01_A.PAT", 1, true},
    {"audio.sfx.cars.van.00_a", "CARS/VAN/SOUND", "00_A.PAT", 0, true},
    {"audio.sfx.cars.van.01_a", "CARS/VAN/SOUND", "01_A.PAT", 1, true},
    {"audio.sfx.cars.vw.00_a", "CARS/VW/SOUND", "00_A.WAV", 0, true},
    {"audio.sfx.cars.vw.01_a", "CARS/VW/SOUND", "01_A.WAV", 1, true},

    // General boost (16)
    {"audio.sfx.general.boost.00_boost", "GENERAL/SOUND/BOOST", "00_BOOST.WAV", 0, false},
    {"audio.sfx.general.boost.01_klick", "GENERAL/SOUND/BOOST", "01_KLICK.WAV", 1, false},
    {"audio.sfx.general.boost.02_ok", "GENERAL/SOUND/BOOST", "02_OK.WAV", 2, false},
    {"audio.sfx.general.boost.03_siren", "GENERAL/SOUND/BOOST", "03_SIREN.PAT", 3, false},
    {"audio.sfx.general.boost.04_honk", "GENERAL/SOUND/BOOST", "04_HONK.WAV", 4, false},
    {"audio.sfx.general.boost.05_cool", "GENERAL/SOUND/BOOST", "05_COOL.WAV", 5, false},
    {"audio.sfx.general.boost.06_jeep", "GENERAL/SOUND/BOOST", "06_JEEP.WAV", 6, false},
    {"audio.sfx.general.boost.07_cop", "GENERAL/SOUND/BOOST", "07_COP.PAT", 7, false},
    {"audio.sfx.general.boost.08_cruis", "GENERAL/SOUND/BOOST", "08_CRUIS.WAV", 8, false},
    {"audio.sfx.general.boost.09_schoo", "GENERAL/SOUND/BOOST", "09_SCHOO.WAV", 9, false},
    {"audio.sfx.general.boost.10_monst", "GENERAL/SOUND/BOOST", "10_MONST.WAV", 10, false},
    {"audio.sfx.general.boost.11_bug", "GENERAL/SOUND/BOOST", "11_BUG.WAV", 11, false},
    {"audio.sfx.general.boost.12_truck", "GENERAL/SOUND/BOOST", "12_TRUCK.WAV", 12, false},
    {"audio.sfx.general.boost.13_bad", "GENERAL/SOUND/BOOST", "13_BAD.WAV", 13, false},
    {"audio.sfx.general.boost.14_doggi", "GENERAL/SOUND/BOOST", "14_DOGGI.WAV", 14, false},
    {"audio.sfx.general.boost.15_super", "GENERAL/SOUND/BOOST", "15_SUPER.WAV", 15, false},

    // General coll (10)
    {"audio.sfx.general.coll.00_me_me", "GENERAL/SOUND/COLL", "00_ME_ME.PAT", 0, false},
    {"audio.sfx.general.coll.01_me_jo", "GENERAL/SOUND/COLL", "01_ME_JO.XI", 1, false},
    {"audio.sfx.general.coll.02_gniss", "GENERAL/SOUND/COLL", "02_GNISS.PAT", 2, false},
    {"audio.sfx.general.coll.03_duns", "GENERAL/SOUND/COLL", "03_DUNS.PAT", 3, false},
    {"audio.sfx.general.coll.04_explo", "GENERAL/SOUND/COLL", "04_EXPLO.WAV", 4, false},
    {"audio.sfx.general.coll.05_wadea", "GENERAL/SOUND/COLL", "05_WADEA.PAT", 5, false},
    {"audio.sfx.general.coll.06_mos", "GENERAL/SOUND/COLL", "06_MOS.WAV", 6, false},
    {"audio.sfx.general.coll.07_omos", "GENERAL/SOUND/COLL", "07_OMOS.WAV", 7, false},
    {"audio.sfx.general.coll.08_tinye", "GENERAL/SOUND/COLL", "08_TINYE.WAV", 8, false},
    {"audio.sfx.general.coll.09_landa", "GENERAL/SOUND/COLL", "09_LANDA.WAV", 9, false},

    // General div (6)
    {"audio.sfx.general.div.00_redye", "GENERAL/SOUND/DIV", "00_REDYE.PAT", 0, false},
    {"audio.sfx.general.div.01_green", "GENERAL/SOUND/DIV", "01_GREEN.PAT", 1, false},
    {"audio.sfx.general.div.02_gear", "GENERAL/SOUND/DIV", "02_GEAR.PAT", 2, false},
    {"audio.sfx.general.div.03_start", "GENERAL/SOUND/DIV", "03_START.WAV", 3, false},
    {"audio.sfx.general.div.04_ghost", "GENERAL/SOUND/DIV", "04_GHOST.WAV", 4, false},
    {"audio.sfx.general.div.05_swosh", "GENERAL/SOUND/DIV", "05_SWOSH.WAV", 5, false},

    // General roll (5)
    {"audio.sfx.general.roll.00_r_asf", "GENERAL/SOUND/ROLL", "00_R_ASF.XI", 0, true},
    {"audio.sfx.general.roll.01_r_gra", "GENERAL/SOUND/ROLL", "01_R_GRA.XI", 1, true},
    {"audio.sfx.general.roll.02_r_mud", "GENERAL/SOUND/ROLL", "02_R_MUD.XI", 2, true},
    {"audio.sfx.general.roll.03_r_san", "GENERAL/SOUND/ROLL", "03_R_SAN.XI", 3, true},
    {"audio.sfx.general.roll.04_r_sno", "GENERAL/SOUND/ROLL", "04_R_SNO.XI", 4, true},

    // General skid (5)
    {"audio.sfx.general.skid.00_s_asf", "GENERAL/SOUND/SKID", "00_S_ASF.XI", 0, true},
    {"audio.sfx.general.skid.01_s_gra", "GENERAL/SOUND/SKID", "01_S_GRA.PAT", 1, true},
    {"audio.sfx.general.skid.02_s_mud", "GENERAL/SOUND/SKID", "02_S_MUD.XI", 2, true},
    {"audio.sfx.general.skid.03_s_san", "GENERAL/SOUND/SKID", "03_S_SAN.PAT", 3, true},
    {"audio.sfx.general.skid.04_s_sno", "GENERAL/SOUND/SKID", "04_S_SNO.PAT", 4, true},

    // Levels: Austria (8)
    {"audio.sfx.levels.austria.00_lavin", "LEVELS/AUSTRIA/SOUND", "00_LAVIN.WAV", 0, false},
    {"audio.sfx.levels.austria.01_klock", "LEVELS/AUSTRIA/SOUND", "01_KLOCK.PAT", 1, false},
    {"audio.sfx.levels.austria.02_wind", "LEVELS/AUSTRIA/SOUND", "02_WIND.WAV", 2, false},
    {"audio.sfx.levels.austria.03_kano", "LEVELS/AUSTRIA/SOUND", "03_KANO.PAT", 3, false},
    {"audio.sfx.levels.austria.04_lift", "LEVELS/AUSTRIA/SOUND", "04_LIFT.PAT", 4, false},
    {"audio.sfx.levels.austria.05_jodel", "LEVELS/AUSTRIA/SOUND", "05_JODEL.WAV", 5, false},
    {"audio.sfx.levels.austria.06_bells", "LEVELS/AUSTRIA/SOUND", "06_BELLS.PAT", 6, false},
    {"audio.sfx.levels.austria.07_stenm", "LEVELS/AUSTRIA/SOUND", "07_STENM.PAT", 7, false},

    // Levels: Brazil (8)
    {"audio.sfx.levels.brazil.00_djung", "LEVELS/BRAZIL/SOUND", "00_DJUNG.WAV", 0, false},
    {"audio.sfx.levels.brazil.01_djung", "LEVELS/BRAZIL/SOUND", "01_DJUNG.WAV", 1, false},
    {"audio.sfx.levels.brazil.02_djung", "LEVELS/BRAZIL/SOUND", "02_DJUNG.WAV", 2, false},
    {"audio.sfx.levels.brazil.03_djung", "LEVELS/BRAZIL/SOUND", "03_DJUNG.WAV", 3, false},
    {"audio.sfx.levels.brazil.04_djung", "LEVELS/BRAZIL/SOUND", "04_DJUNG.WAV", 4, false},
    {"audio.sfx.levels.brazil.05_djung", "LEVELS/BRAZIL/SOUND", "05_DJUNG.WAV", 5, false},
    {"audio.sfx.levels.brazil.06_tribe", "LEVELS/BRAZIL/SOUND", "06_TRIBE.WAV", 6, false},
    {"audio.sfx.levels.brazil.07_fors", "LEVELS/BRAZIL/SOUND", "07_FORS.PAT", 7, false},

    // Levels: Canada (13)
    {"audio.sfx.levels.canada.00_rain", "LEVELS/CANADA/SOUND", "00_RAIN.WAV", 0, false},
    {"audio.sfx.levels.canada.01_thund", "LEVELS/CANADA/SOUND", "01_THUND.PAT", 1, false},
    {"audio.sfx.levels.canada.02_light", "LEVELS/CANADA/SOUND", "02_LIGHT.PAT", 2, false},
    {"audio.sfx.levels.canada.03_train", "LEVELS/CANADA/SOUND", "03_TRAIN.WAV", 3, false},
    {"audio.sfx.levels.canada.04_water", "LEVELS/CANADA/SOUND", "04_WATER.PAT", 4, false},
    {"audio.sfx.levels.canada.06_trakt", "LEVELS/CANADA/SOUND", "06_TRAKT.PAT", 6, false},
    {"audio.sfx.levels.canada.07_bell", "LEVELS/CANADA/SOUND", "07_BELL.WAV", 7, false},
    {"audio.sfx.levels.canada.08_farm", "LEVELS/CANADA/SOUND", "08_FARM.WAV", 8, false},
    {"audio.sfx.levels.canada.09_for", "LEVELS/CANADA/SOUND", "09_FOR.WAV", 9, false},
    {"audio.sfx.levels.canada.10_for", "LEVELS/CANADA/SOUND", "10_FOR.WAV", 10, false},
    {"audio.sfx.levels.canada.11_for", "LEVELS/CANADA/SOUND", "11_FOR.WAV", 11, false},
    {"audio.sfx.levels.canada.12_for", "LEVELS/CANADA/SOUND", "12_FOR.WAV", 12, false},
    {"audio.sfx.levels.canada.13_fact", "LEVELS/CANADA/SOUND", "13_FACT.WAV", 13, false},

    // Levels: Carib (8)
    {"audio.sfx.levels.carib.00_wave", "LEVELS/CARIB/SOUND", "00_WAVE.WAV", 0, false},
    {"audio.sfx.levels.carib.01_samba", "LEVELS/CARIB/SOUND", "01_SAMBA.WAV", 1, false},
    {"audio.sfx.levels.carib.02_wave", "LEVELS/CARIB/SOUND", "02_WAVE.WAV", 2, false},
    {"audio.sfx.levels.carib.03_wave", "LEVELS/CARIB/SOUND", "03_WAVE.WAV", 3, false},
    {"audio.sfx.levels.carib.04_wave", "LEVELS/CARIB/SOUND", "04_WAVE.WAV", 4, false},
    {"audio.sfx.levels.carib.05_wave", "LEVELS/CARIB/SOUND", "05_WAVE.WAV", 5, false},
    {"audio.sfx.levels.carib.06_wave", "LEVELS/CARIB/SOUND", "06_WAVE.WAV", 6, false},
    {"audio.sfx.levels.carib.07_boat", "LEVELS/CARIB/SOUND", "07_BOAT.WAV", 7, false},

    // Levels: Iceland (9)
    {"audio.sfx.levels.iceland.00_vulca", "LEVELS/ICELAND/SOUND", "00_VULCA.WAV", 0, false},
    {"audio.sfx.levels.iceland.01_boat", "LEVELS/ICELAND/SOUND", "01_BOAT.WAV", 1, false},
    {"audio.sfx.levels.iceland.02_wave", "LEVELS/ICELAND/SOUND", "02_WAVE.WAV", 2, false},
    {"audio.sfx.levels.iceland.03_for", "LEVELS/ICELAND/SOUND", "03_FOR.WAV", 3, false},
    {"audio.sfx.levels.iceland.04_fores", "LEVELS/ICELAND/SOUND", "04_FORES.WAV", 4, false},
    {"audio.sfx.levels.iceland.05_klunk", "LEVELS/ICELAND/SOUND", "05_KLUNK.PAT", 5, false},
    {"audio.sfx.levels.iceland.06_fors", "LEVELS/ICELAND/SOUND", "06_FORS.PAT", 6, false},
    {"audio.sfx.levels.iceland.07_wind", "LEVELS/ICELAND/SOUND", "07_WIND.WAV", 7, false},
    {"audio.sfx.levels.iceland.08_wind", "LEVELS/ICELAND/SOUND", "08_WIND.WAV", 8, false},

    // Levels: Japan (8)
    {"audio.sfx.levels.japan.00_jam", "LEVELS/JAPAN/SOUND", "00_JAM.WAV", 0, false},
    {"audio.sfx.levels.japan.01_city", "LEVELS/JAPAN/SOUND", "01_CITY.WAV", 1, false},
    {"audio.sfx.levels.japan.02_city", "LEVELS/JAPAN/SOUND", "02_CITY.WAV", 2, false},
    {"audio.sfx.levels.japan.03_train", "LEVELS/JAPAN/SOUND", "03_TRAIN.WAV", 3, false},
    {"audio.sfx.levels.japan.04_fligh", "LEVELS/JAPAN/SOUND", "04_FLIGH.WAV", 4, false},
    {"audio.sfx.levels.japan.05_sir1", "LEVELS/JAPAN/SOUND", "05_SIR1.WAV", 5, false},
    {"audio.sfx.levels.japan.06_sir3", "LEVELS/JAPAN/SOUND", "06_SIR3.WAV", 6, false},
    {"audio.sfx.levels.japan.08_fog", "LEVELS/JAPAN/SOUND", "08_FOG.WAV", 8, false},

    // Levels: USA (9)
    {"audio.sfx.levels.usa.00_truck", "LEVELS/USA/SOUND", "00_TRUCK.PAT", 0, false},
    {"audio.sfx.levels.usa.01_tuta", "LEVELS/USA/SOUND", "01_TUTA.PAT", 1, false},
    {"audio.sfx.levels.usa.02_syrsa", "LEVELS/USA/SOUND", "02_SYRSA.WAV", 2, false},
    {"audio.sfx.levels.usa.03_city", "LEVELS/USA/SOUND", "03_CITY.WAV", 3, false},
    {"audio.sfx.levels.usa.04_gruva", "LEVELS/USA/SOUND", "04_GRUVA.PAT", 4, false},
    {"audio.sfx.levels.usa.05_smedj", "LEVELS/USA/SOUND", "05_SMEDJ.PAT", 5, false},
    {"audio.sfx.levels.usa.06_torna", "LEVELS/USA/SOUND", "06_TORNA.PAT", 6, false},
    {"audio.sfx.levels.usa.07_gam", "LEVELS/USA/SOUND", "07_GAM.PAT", 7, false},
    {"audio.sfx.levels.usa.08_tohit", "LEVELS/USA/SOUND", "08_TOHIT.PAT", 8, false},
}};

} // namespace rd::assets::detail
