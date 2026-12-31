#include "../apps/racing_dynamite/profile.hpp"
#include "headless_backend.hpp"
#include <rd/assets/tfx_patch.hpp>
#include <rd/core/engine.hpp>
#include <rd/enhanced/enhanced_config.hpp>
#include <rd/enhanced/enhanced_save.hpp>
#include <rd/launcher/extractor.hpp>
#include <rd/launcher/launcher_config.hpp>
#include <rd/launcher/validator.hpp>

#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <functional>
#include <iostream>
#include <map>
#include <sndfile.h>
#include <source_location>
#include <stdexcept>
#include <string>
#include <vector>

namespace {

void require(bool cond, const std::string& msg = {},
             std::source_location where = std::source_location::current()) {
    if (!cond) {
        throw std::runtime_error(std::string(where.file_name()) + ":" +
                                 std::to_string(where.line()) + ": " +
                                 (msg.empty() ? "assertion failed" : msg));
    }
}

struct ScopedTempDir {
    std::filesystem::path path;
    explicit ScopedTempDir(std::string_view tag) {
        const char* scratch = std::getenv("RACING_BUILD_SCRATCH");
        const std::filesystem::path base =
            (scratch && scratch[0]) ? std::filesystem::path(scratch)
                                    : std::filesystem::temp_directory_path();
        std::string tmpl = (base / ("rd_launcher_test_" + std::string(tag) + "_XXXXXX")).string();
        if (!mkdtemp(tmpl.data())) {
            throw std::runtime_error("mkdtemp failed for " + tmpl);
        }
        path = tmpl;
    }
    ~ScopedTempDir() {
        std::error_code ec;
        if (!path.empty()) std::filesystem::remove_all(path, ec);
    }
};

std::vector<rd::u8> read_all_bytes(const std::filesystem::path& p) {
    std::ifstream in(p, std::ios::binary);
    require(bool(in), "cannot read " + p.string());
    return std::vector<rd::u8>((std::istreambuf_iterator<char>(in)),
                               std::istreambuf_iterator<char>());
}

void write_all_bytes(const std::filesystem::path& p, const std::vector<rd::u8>& bytes) {
    std::filesystem::create_directories(p.parent_path());
    std::ofstream out(p, std::ios::binary | std::ios::trunc);
    require(bool(out), "cannot write " + p.string());
    out.write(reinterpret_cast<const char*>(bytes.data()),
              static_cast<std::streamsize>(bytes.size()));
    out.close();
    require(bool(out), "flush failed " + p.string());
}

void put_le32(std::vector<rd::u8>& buf, std::size_t off, rd::u32 v) {
    buf[off + 0] = static_cast<rd::u8>(v & 0xFFu);
    buf[off + 1] = static_cast<rd::u8>((v >> 8) & 0xFFu);
    buf[off + 2] = static_cast<rd::u8>((v >> 16) & 0xFFu);
    buf[off + 3] = static_cast<rd::u8>((v >> 24) & 0xFFu);
}

void put_be32(std::vector<rd::u8>& buf, std::size_t off, rd::u32 v) {
    buf[off + 0] = static_cast<rd::u8>((v >> 24) & 0xFFu);
    buf[off + 1] = static_cast<rd::u8>((v >> 16) & 0xFFu);
    buf[off + 2] = static_cast<rd::u8>((v >> 8) & 0xFFu);
    buf[off + 3] = static_cast<rd::u8>(v & 0xFFu);
}

void put_both32(std::vector<rd::u8>& buf, std::size_t off, rd::u32 v) {
    put_le32(buf, off, v);
    put_be32(buf, off + 4, v);
}

struct IsoNode {
    std::string name;
    bool is_dir = false;
    std::vector<rd::u8> data;
    std::vector<IsoNode> children;
    rd::u32 lba = 0;
    rd::u32 size = 0;
};

void append_dir_record(std::vector<rd::u8>& dir, const std::string& name, rd::u32 lba,
                       rd::u32 size, bool is_dir) {
    const std::size_t pad = (name.size() % 2 == 0) ? 1 : 0;
    const std::size_t rec_len = 33 + name.size() + pad;
    if ((dir.size() % 2048) + rec_len > 2048) {
        dir.resize(((dir.size() / 2048) + 1) * 2048, 0);
    }
    const std::size_t base = dir.size();
    dir.resize(base + rec_len, 0);
    dir[base] = static_cast<rd::u8>(rec_len);
    put_both32(dir, base + 2, lba);
    put_both32(dir, base + 10, size);
    dir[base + 25] = is_dir ? 0x02u : 0x00u;
    dir[base + 32] = static_cast<rd::u8>(name.size());
    std::memcpy(dir.data() + base + 33, name.data(), name.size());
}

std::vector<rd::u8> build_synthetic_iso(bool raw_2352) {
    IsoNode root{};
    root.name = "";
    root.is_dir = true;

    auto make_file = [](std::string name, std::string content) {
        IsoNode n{};
        n.name = std::move(name) + ";1";
        n.data.assign(content.begin(), content.end());
        return n;
    };
    auto make_dir = [](std::string name) {
        IsoNode n{};
        n.name = std::move(name);
        n.is_dir = true;
        return n;
    };

    IsoNode levels = make_dir("LEVELS");
    for (const char* tr : {"CANADA", "USA", "CARIB", "BRAZIL", "AUSTRIA", "ICELAND", "JAPAN"}) {
        IsoNode d = make_dir(tr);
        d.children.push_back(make_file(std::string(tr) + ".PLC", "plcdata"));
        levels.children.push_back(std::move(d));
    }
    IsoNode cars = make_dir("CARS");
    cars.children.push_back(make_file("ENGINE.INF", "engine_curve=1\n"));
    IsoNode baltazar = make_dir("BALTAZAR");
    baltazar.children.push_back(make_file("MENU.DAT", "menu"));
    IsoNode fonts = make_dir("FONTS");
    fonts.children.push_back(make_file("MAIN.FNT", "font"));
    IsoNode directx = make_dir("DIRECTX");
    directx.children.push_back(make_file("DXSETUP.EXE", "excluded"));

    root.children.push_back(std::move(levels));
    root.children.push_back(std::move(cars));
    root.children.push_back(std::move(baltazar));
    root.children.push_back(std::move(fonts));
    root.children.push_back(std::move(directx));
    root.children.push_back(make_file("MENUBKG.DAT", "menubkg"));
    root.children.push_back(make_file("N_SYSGFX.PIC", "sysgfx"));
    root.children.push_back(make_file("AUTORUN.INF", "excluded"));
    root.children.push_back(make_file("IGN_WIN.EXE", "excluded"));
    root.children.push_back(make_file("TEST.DLL", "excluded"));

    std::vector<std::vector<rd::u8>> sectors(17, std::vector<rd::u8>(2048, 0));
    auto alloc_sectors = [&](const std::vector<rd::u8>& bytes) -> rd::u32 {
        const rd::u32 start = static_cast<rd::u32>(sectors.size());
        const rd::u32 count =
            bytes.empty() ? 1u : static_cast<rd::u32>((bytes.size() + 2047) / 2048);
        for (rd::u32 s = 0; s < count; ++s) {
            std::vector<rd::u8> sec(2048, 0);
            const std::size_t off = std::size_t(s) * 2048;
            if (off < bytes.size()) {
                const std::size_t take = std::min<std::size_t>(2048, bytes.size() - off);
                std::memcpy(sec.data(), bytes.data() + off, take);
            }
            sectors.push_back(std::move(sec));
        }
        return start;
    };

    std::function<void(IsoNode&, rd::u32)> layout = [&](IsoNode& node, rd::u32 parent_lba) {
        if (!node.is_dir) {
            node.size = static_cast<rd::u32>(node.data.size());
            node.lba = alloc_sectors(node.data);
            return;
        }
        for (auto& ch : node.children) {
            if (!ch.is_dir) layout(ch, 0);
        }
        // Reserve own directory first (single sector suffices for test tree).
        const rd::u32 my_lba = static_cast<rd::u32>(sectors.size());
        sectors.emplace_back(2048, 0);
        for (auto& ch : node.children) {
            if (ch.is_dir) layout(ch, my_lba);
        }
        std::vector<rd::u8> dir;
        append_dir_record(dir, std::string(1, '\0'), my_lba, 2048, true);
        append_dir_record(dir, std::string(1, '\x01'), parent_lba ? parent_lba : my_lba, 2048, true);
        for (const auto& ch : node.children) {
            append_dir_record(dir, ch.name, ch.lba, ch.size, ch.is_dir);
        }
        require(dir.size() <= 2048, "synthetic dir exceeded one sector");
        std::memcpy(sectors[my_lba].data(), dir.data(), dir.size());
        node.lba = my_lba;
        node.size = 2048;
    };
    layout(root, 0);

    // PVD at sector 16
    auto& pvd = sectors[16];
    pvd[0] = 0x01;
    std::memcpy(pvd.data() + 1, "CD001", 5);
    pvd[6] = 0x01;
    put_both32(pvd, 80, static_cast<rd::u32>(sectors.size()));
    pvd[156] = 34;
    put_both32(pvd, 156 + 2, root.lba);
    put_both32(pvd, 156 + 10, root.size);
    pvd[156 + 25] = 0x02;
    pvd[156 + 32] = 1;
    pvd[156 + 33] = 0;

    if (!raw_2352) {
        std::vector<rd::u8> out;
        out.reserve(sectors.size() * 2048);
        for (const auto& s : sectors) out.insert(out.end(), s.begin(), s.end());
        return out;
    }

    static constexpr rd::u8 kSync[12] = {0x00, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF,
                                         0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0x00};
    std::vector<rd::u8> out;
    out.reserve(sectors.size() * 2352);
    for (std::size_t i = 0; i < sectors.size(); ++i) {
        std::vector<rd::u8> raw(2352, 0);
        std::memcpy(raw.data(), kSync, 12);
        raw[15] = 1; // MODE 1
        std::memcpy(raw.data() + 16, sectors[i].data(), 2048);
        out.insert(out.end(), raw.begin(), raw.end());
    }
    return out;
}

void write_pcm_sectors(std::vector<rd::u8>& bin, int sectors, double freq_hz) {
    constexpr int kRate = 44100;
    const std::size_t total_frames = std::size_t(sectors) * 588;
    const std::size_t base = bin.size();
    bin.resize(base + total_frames * 4, 0);
    for (std::size_t i = 0; i < total_frames; ++i) {
        const double s = std::sin(2.0 * 3.14159265358979323846 * freq_hz * double(i) / double(kRate));
        const rd::i16 v = static_cast<rd::i16>(s * 12000.0);
        std::memcpy(bin.data() + base + i * 4, &v, 2);
        std::memcpy(bin.data() + base + i * 4 + 2, &v, 2);
    }
}

void write_wav_file(const std::filesystem::path& path, int frames, double freq_hz) {
    std::filesystem::create_directories(path.parent_path());
    SF_INFO info{};
    info.samplerate = 44100;
    info.channels = 2;
    info.format = SF_FORMAT_WAV | SF_FORMAT_PCM_16;
    SNDFILE* sf = sf_open(path.c_str(), SFM_WRITE, &info);
    require(sf != nullptr, "cannot open wav for write");
    std::vector<rd::i16> pcm(std::size_t(frames) * 2);
    for (int i = 0; i < frames; ++i) {
        const double s = std::sin(2.0 * 3.14159265358979323846 * freq_hz * double(i) / 44100.0);
        const rd::i16 v = static_cast<rd::i16>(s * 10000.0);
        pcm[std::size_t(i) * 2] = v;
        pcm[std::size_t(i) * 2 + 1] = v;
    }
    require(sf_writef_short(sf, pcm.data(), frames) == frames, "wav write failed");
    sf_close(sf);
}

void test_sha1_and_hashes() {
    auto s = [](const char* txt) {
        return rd::launcher::sha1_bytes(
            std::span<const rd::u8>(reinterpret_cast<const rd::u8*>(txt), std::strlen(txt)));
    };
    require(s("") == "da39a3ee5e6b4b0d3255bfef95601890afd80709", "sha1 empty");
    require(s("abc") == "a9993e364706816aba3e25717850c26c9cd0d89d", "sha1 abc");
    require(s("abcdbcdecdefdefgefghfghighijhijkijkljklmklmnlmnomnopnopq") ==
                "84983e441c3bd26ebaae4aa1f95129e5e54670f1",
            "sha1 56-byte vector");

    require(rd::launcher::lookup_known_hash("f670bc866a4405f30ac5c93770ced36f859fbaed").has_value(),
            "known game.gog hash");
    require(rd::launcher::lookup_known_hash("e1d9f3a7e348ea7b0e64d673ab0ee9cec4a19604").has_value(),
            "known MAINDOS.EXE hash");
    require(rd::launcher::lookup_known_hash("d5d6909ee8a51122d89d622ce493459d8991fd6d").has_value(),
            "known IGN_WIN.EXE hash");
    require(!rd::launcher::lookup_known_hash("0000000000000000000000000000000000000000").has_value(),
            "unknown hash");
    std::cout << "  [OK] SHA-1 vectors and known hashes\n";
}

void test_iso_extraction(const std::filesystem::path& tmp) {
    for (bool raw : {false, true}) {
        const auto img = tmp / (raw ? "game.gog" : "ignition.iso");
        const auto out = tmp / (raw ? "out_gog_img" : "out_iso");
        write_all_bytes(img, build_synthetic_iso(raw));
        const auto res = rd::launcher::extract_media(img, out);
        require(res.ok, "extract iso/gog failed: " + res.error);
        require(std::filesystem::is_regular_file(out / "data/CARS/ENGINE.INF"), "ENGINE.INF kept");
        require(!std::filesystem::exists(out / "data/DIRECTX"), "DIRECTX skipped");
        require(!std::filesystem::exists(out / "data/AUTORUN.INF"), "AUTORUN.INF skipped");
        require(!std::filesystem::exists(out / "data/IGN_WIN.EXE"), "IGN_WIN.EXE skipped");
        require(!std::filesystem::exists(out / "data/TEST.DLL"), "TEST.DLL skipped");
        const auto rep = rd::launcher::validate_assets(out);
        require(rep.valid && rep.tracks_found == 7, "extracted assets valid with 7 tracks");
    }
    std::cout << "  [OK] ISO-9660 extraction (2048-byte ISO and 2352-byte MODE1/2352)\n";

    // Extractor hardening: cancel abort, invalid CUE MSF/ordering/bounds, and ISO control bytes.
    {
        const auto cancel_img = tmp / "cancel.iso";
        write_all_bytes(cancel_img, build_synthetic_iso(false));
        std::atomic<bool> cancel{true};
        const auto cres = rd::launcher::extract_media(cancel_img, tmp / "out_cancel", {}, &cancel);
        require(!cres.ok, "pre-cancelled extract_media must fail");

        const auto bin_path = tmp / "bad.bin";
        write_all_bytes(bin_path, std::vector<rd::u8>(2352 * 10, 0));

        // Trailing garbage in MSF
        const auto cue_garbage = tmp / "bad_msf.cue";
        {
            std::ofstream f(cue_garbage);
            f << "FILE \"bad.bin\" BINARY\n  TRACK 01 MODE1/2352\n    INDEX 01 00:00:00xyz\n";
        }
        require(!rd::launcher::extract_media(cue_garbage, tmp / "out_cue_garbage").ok,
                "CUE with trailing garbage in MSF must fail");

        // mm > 999
        const auto cue_mm = tmp / "bad_mm.cue";
        {
            std::ofstream f(cue_mm);
            f << "FILE \"bad.bin\" BINARY\n  TRACK 02 AUDIO\n    INDEX 01 1000:00:00\n";
        }
        require(!rd::launcher::extract_media(cue_mm, tmp / "out_cue_mm").ok,
                "CUE with mm > 999 must fail");

        // TRACK before FILE
        const auto cue_order = tmp / "bad_order.cue";
        {
            std::ofstream f(cue_order);
            f << "TRACK 01 MODE1/2352\nFILE \"bad.bin\" BINARY\n    INDEX 01 00:00:00\n";
        }
        require(!rd::launcher::extract_media(cue_order, tmp / "out_cue_order").ok,
                "CUE with TRACK before FILE must fail");

        // Out-of-bounds sector range
        const auto cue_oob = tmp / "bad_oob.cue";
        {
            std::ofstream f(cue_oob);
            f << "FILE \"bad.bin\" BINARY\n  TRACK 01 MODE1/2352\n    INDEX 01 00:02:00\n";
        }
        require(!rd::launcher::extract_media(cue_oob, tmp / "out_cue_oob").ok,
                "CUE with out-of-bounds sector range must fail");

        // ISO entry containing control byte 0x07 must fail extraction cleanly
        auto ctrl_iso = build_synthetic_iso(false);
        const std::string needle = "ENGINE.INF";
        auto it = std::search(ctrl_iso.begin(), ctrl_iso.end(), needle.begin(), needle.end());
        if (it != ctrl_iso.end()) {
            it[2] = 0x07;
            const auto ctrl_img = tmp / "ctrl.iso";
            write_all_bytes(ctrl_img, ctrl_iso);
            const auto rctrl = rd::launcher::extract_media(ctrl_img, tmp / "out_ctrl");
            require(!rctrl.ok, "ISO filename with control byte must fail extraction");
        }
    }
}

void test_cue_bin_and_cd_audio(const std::filesystem::path& tmp) {
    auto bin = build_synthetic_iso(true);
    const int t1_end = static_cast<int>(bin.size() / 2352);
    // Track 02 audio: 75 sectors (1 second)
    write_pcm_sectors(bin, 75, 440.0);
    // Standard 2-second (150-sector) INDEX 00 pregap before track 03
    const int t3_idx00 = t1_end + 75;
    bin.resize(bin.size() + 150 * 2352, 0);
    const int t3_idx01 = t3_idx00 + 150;
    // Track 03 audio: 75 sectors (1 second)
    write_pcm_sectors(bin, 75, 660.0);

    auto fmt_msf = [](int frames) {
        int m = frames / (60 * 75);
        int s = (frames / 75) % 60;
        int f = frames % 75;
        char buf[32]{};
        std::snprintf(buf, sizeof(buf), "%02d:%02d:%02d", m, s, f);
        return std::string(buf);
    };

    const auto bin_path = tmp / "IGNITION.BIN";
    const auto cue_path = tmp / "IGNITION.CUE";
    write_all_bytes(bin_path, bin);
    {
        std::ofstream cue(cue_path);
        cue << "FILE \"IGNITION.BIN\" BINARY\n"
            << "  TRACK 01 MODE1/2352\n"
            << "    INDEX 01 00:00:00\n"
            << "  TRACK 02 AUDIO\n"
            << "    PREGAP 00:02:00\n"
            << "    INDEX 01 " << fmt_msf(t1_end) << "\n"
            << "  TRACK 03 AUDIO\n"
            << "    INDEX 00 " << fmt_msf(t3_idx00) << "\n"
            << "    INDEX 01 " << fmt_msf(t3_idx01) << "\n";
    }

    const auto out = tmp / "out_cue";
    const auto res = rd::launcher::extract_media(cue_path, out);
    require(res.ok, "CUE/BIN extraction failed: " + res.error);
    require(res.music_tracks == 2, "expected 2 audio tracks");
    require(std::filesystem::is_regular_file(out / "music/track02.flac"), "track02.flac missing");
    require(std::filesystem::is_regular_file(out / "music/track03.flac"), "track03.flac missing");
    require(std::filesystem::is_regular_file(out / "toc.json"), "toc.json missing");

    const auto rep = rd::launcher::validate_assets(out);
    require(rep.valid && rep.tracks_found == 7 && rep.music_tracks == 2 && rep.toc_valid,
            "CUE/BIN validation failed");

    rd::headless::TocCdAudio cd(out / "toc.json");
    require(cd.probe_media(), "TocCdAudio probe failed");
    require(cd.track_count() == 3, "expected 3 tracks in TOC");
    rd::hal::CdTrackInfo t2{};
    require(cd.query_track(2, t2) && !t2.is_data, "track 2 query failed");
    require(cd.play_range(t2.start_frame, t2.start_frame + 10), "play_range failed");
    std::vector<rd::i16> stereo(2048, 0);
    cd.mix_into(stereo, 44100);
    bool nonzero = false;
    for (rd::i16 s : stereo) {
        if (s != 0) {
            nonzero = true;
            break;
        }
    }
    require(nonzero, "TocCdAudio mix_into produced silence");
    std::cout << "  [OK] Single-FILE CUE/BIN + FLAC + TocCdAudio round-trip\n";
}

void test_gog_folder_and_ins(const std::filesystem::path& tmp) {
    const auto gog_dir = tmp / "gog_install";
    std::filesystem::create_directories(gog_dir / "MUSIC");
    write_all_bytes(gog_dir / "game.gog", build_synthetic_iso(true));
    write_wav_file(gog_dir / "MUSIC/Track02.wav", 44100, 330.0);
    write_wav_file(gog_dir / "MUSIC/Track03.wav", 44100, 550.0);
    {
        std::ofstream ins(gog_dir / "game.ins");
        ins << "FILE \"game.gog\" BINARY\r\n"
            << "  TRACK 01 MODE1/2352\r\n"
            << "    INDEX 01 00:00:00\r\n"
            << "FILE \"MUSIC\\Track02.wav\" MP3\r\n"
            << "  TRACK 02 AUDIO\r\n"
            << "    INDEX 01 00:00:00\r\n"
            << "FILE \"MUSIC\\Track03.wav\" MP3\r\n"
            << "  TRACK 03 AUDIO\r\n"
            << "    INDEX 01 00:00:00\r\n";
    }

    const auto out_dir = tmp / "out_gog_dir";
    const auto res_dir = rd::launcher::extract_media(gog_dir, out_dir);
    require(res_dir.ok && res_dir.music_tracks == 2, "GOG folder extract failed");
    const auto rep = rd::launcher::validate_assets(out_dir);
    require(rep.valid && rep.music_tracks == 2 && rep.toc_valid, "GOG folder validate failed");
    rd::headless::TocCdAudio cd(out_dir / "toc.json");
    require(cd.probe_media() && cd.track_count() == 3, "GOG TocCdAudio failed");

    const auto out_ins = tmp / "out_gog_ins";
    const auto res_ins = rd::launcher::extract_media(gog_dir / "game.ins", out_ins);
    require(res_ins.ok && res_ins.music_tracks == 2, "GOG game.ins extract failed");
    std::cout << "  [OK] GOG folder and game.ins extraction + TocCdAudio\n";
}

void test_mounted_dir_and_missing_innoextract(const std::filesystem::path& tmp) {
    // Mounted directory copy
    const auto mounted = tmp / "mounted_cd";
    for (const char* tr : {"CANADA", "USA", "CARIB", "BRAZIL", "AUSTRIA", "ICELAND", "JAPAN"}) {
        write_all_bytes(mounted / "LEVELS" / tr / (std::string(tr) + ".PLC"), {'p'});
    }
    write_all_bytes(mounted / "CARS/ENGINE.INF", {'e'});
    write_all_bytes(mounted / "BALTAZAR/M.DAT", {'m'});
    write_all_bytes(mounted / "FONTS/F.FNT", {'f'});
    write_all_bytes(mounted / "MENUBKG.DAT", {'b'});
    write_all_bytes(mounted / "N_SYSGFX.PIC", {'g'});

    const auto out = tmp / "out_mounted";
    const auto res = rd::launcher::extract_media(mounted, out);
    require(res.ok, "mounted dir extract failed: " + res.error);
    require(rd::launcher::validate_assets(out).valid, "mounted dir validation failed");

    // Missing innoextract fallback
    const auto dummy_exe = tmp / "setup_ignition.exe";
    write_all_bytes(dummy_exe, {'M', 'Z'});
    const char* old_path = std::getenv("PATH");
    const std::string saved_path = old_path ? old_path : "";
    setenv("PATH", "", 1);
    const auto exe_res = rd::launcher::extract_media(dummy_exe, tmp / "out_exe");
    if (old_path) setenv("PATH", saved_path.c_str(), 1);
    else unsetenv("PATH");
    require(!exe_res.ok, "expected failure without innoextract");
    require(exe_res.error.find("innoextract") != std::string::npos,
            "error should mention innoextract");
    require(exe_res.error.find("game.gog") != std::string::npos,
            "error should suggest game.gog");
    std::cout << "  [OK] Mounted directory copy and missing innoextract fallback\n";
}

void test_launcher_config_roundtrip(const std::filesystem::path& tmp) {
    const auto cfg_path = tmp / "pref/launcher.json";
    rd::launcher::LauncherConfig cfg{};
    cfg.assets_dir = tmp / "assets";
    cfg.music_dir = tmp / "assets/music";
    cfg.toc_path = tmp / "assets/toc.json";
    cfg.source_kind = "retail_cue";
    cfg.validated_at = rd::launcher::utc_timestamp_now();
    cfg.data_valid = true;
    cfg.music_tracks = 7;

    std::string err;
    require(rd::launcher::save_launcher_config(cfg_path, cfg, &err), "save launcher.json: " + err);
    rd::launcher::LauncherConfig loaded{};
    require(rd::launcher::load_launcher_config(cfg_path, loaded, &err), "load launcher.json: " + err);
    require(loaded == cfg, "launcher.json round-trip mismatch");

    for (const auto& entry : std::filesystem::directory_iterator(cfg_path.parent_path())) {
        require(entry.path().string().find(".tmp.") == std::string::npos, "temp file leaked");
    }
    std::cout << "  [OK] launcher.json atomic round-trip\n";
}

void test_installation_switch(const std::filesystem::path& tmp) {
    namespace fs = std::filesystem;
    using namespace rd::launcher;
    const auto pref = tmp / "import-pref";
    const auto config_file = pref / "launcher.json";
    const auto installed = tmp / "external";
    const auto image = tmp / "original.iso";
    write_all_bytes(image, build_synthetic_iso(false));
    require(extract_media(image, installed).ok);
    write_all_bytes(installed / "data/N_SYSGFX.PIC", std::vector<rd::u8>(15, 0x42));
    write_all_bytes(installed / "music/track02.wav", {1, 2, 3});
    LauncherConfig initial;
    initial.assets_dir = installed;
    initial.music_dir = installed / "music";
    initial.data_valid = true;
    require(save_launcher_config(config_file, initial));

    auto snapshot = [](const fs::path& dir) {
        std::map<fs::path, std::vector<rd::u8>> files;
        for (const auto& entry : fs::recursive_directory_iterator(dir)) {
            if (entry.is_regular_file())
                files.emplace(entry.path().lexically_relative(dir), read_all_bytes(entry.path()));
        }
        return files;
    };
    const auto original_files = snapshot(installed);
    const auto original_cfg = read_all_bytes(config_file);
    const auto partial = tmp / "partial";
    fs::create_directories(partial / "LEVELS");
    write_all_bytes(partial / "N_SYSGFX.PIC", {});
    require(!extract_media(partial, installed).ok, "refuse to merge into an existing directory");
    for (int attempt = 0; attempt < 3; ++attempt) {
        fs::path abandoned;
        {
            PendingImport pending;
            const auto result = pending.extract(attempt == 0 ? partial : image, pref,
                [attempt](const ExtractProgress& p) {
                    if (attempt == 1 && p.stage == "Extracting game data")
                        throw std::runtime_error("interrupted write");
                });
            abandoned = pending.root();
            require(abandoned.parent_path() == pref && abandoned != installed);
            require(result.ok == (attempt == 2), "incomplete imports must fail");
            if (attempt == 1) require(result.error == "interrupted write");
            if (attempt == 2) {
                // Even a valid candidate is disposable until Continue succeeds.
                require(validate_assets(abandoned).valid);
                write_all_bytes(abandoned / "data/N_SYSGFX.PIC", {});
                require(!validate_assets(abandoned).valid, "empty system sheet accepted");
            }
        }
        require(!fs::exists(abandoned), "abandoned import leaked");
        require(snapshot(installed) == original_files, "modified active files on failed import");
        require(read_all_bytes(config_file) == original_cfg, "modified saved path on failure");
        LauncherConfig saved;
        require(load_launcher_config(config_file, saved) && saved == initial);
        require(resolve_launch_config(pref, {}, &saved).assets_dir == installed);
    }

    fs::path published;
    {
        PendingImport pending;
        require(pending.extract(image, pref).ok);
        published = pending.root();
        auto replacement = resolve_launch_config(pref, published, &initial);
        require(replacement.data_valid && replacement.assets_dir == published);
        require(replacement.music_dir.empty() && replacement.toc_path.empty(),
                "explicit assets inherited stale saved music");
        require(!save_launcher_config(config_file / "unwritable", replacement));
        require(read_all_bytes(config_file) == original_cfg);
        require(save_launcher_config(config_file, replacement));
        pending.keep();
    }
    LauncherConfig saved;
    require(load_launcher_config(config_file, saved) && saved.assets_dir == published);
    require(validate_assets(published).valid && snapshot(installed) == original_files);
    std::cout << "  [OK] Isolated extraction, interruption, cancellation, and installation switch\n";
}

void test_launch_paths(const std::filesystem::path& tmp) {
    namespace fs = std::filesystem;
    using namespace rd::launcher;
    const auto original_cwd = fs::current_path();
    const auto pref = tmp / "startup-pref";
    const auto config_file = pref / "launcher.json";
    const auto assets = tmp / "selected";
    const auto dev = tmp / "development";
    const auto image = tmp / "startup.iso";
    write_all_bytes(image, build_synthetic_iso(false));
    require(extract_media(image, assets).ok && extract_media(image, dev).ok);
    fs::current_path(tmp);
    LauncherConfig selected;
    selected.assets_dir = "selected";
    selected.music_dir = "custom-audio";
    selected.toc_path = "custom-toc.json";
    require(save_launcher_config(config_file, selected));
    fs::create_directory(tmp / "elsewhere");
    fs::current_path(tmp / "elsewhere");
    LauncherConfig saved;
    require(load_launcher_config(config_file, saved));
    const auto installed = resolve_launch_config(pref, {}, &saved);
    require(installed.data_valid && installed.assets_dir == assets);
    require(installed.music_dir == tmp / "custom-audio" && installed.toc_path == tmp / "custom-toc.json");
    const auto override = resolve_launch_config(pref, dev, &saved);
    require(override.assets_dir == dev && override.music_dir.empty() && override.toc_path.empty());
    const auto missing = resolve_launch_config(pref, tmp / "missing", &saved, dev);
    require(missing.assets_dir == tmp / "missing" && !missing.data_valid);
    fs::remove(assets / "data/LEVELS/CANADA/CANADA.PLC");
    const auto fallback = resolve_launch_config(pref, {}, &saved, dev);
    require(fallback.data_valid && fallback.assets_dir == dev && fallback.music_dir.empty());
    fs::current_path(original_cwd);
    std::cout << "  [OK] Launch paths and audio precedence outside the checkout\n";
}

void test_unified_profile_extension(const std::filesystem::path& tmp) {
    const auto prof_dir = tmp / "unified_profile";
    std::filesystem::create_directories(prof_dir / "GHOSTS");

    // Seed real IGN_WIN.BTZ + GHOSTS/MOOSEJAW.GST through rd::sdl::Profile
    {
        rd::EngineContext ctx;
        rd::Engine engine(ctx);
        require(engine.init(), "engine init failed");
        rd::sdl::Profile profile(prof_dir);
        profile.store(engine);

        rd::formats::GstGhost ghost{};
        ghost.car = 1;
        ghost.track = 0;
        ghost.records.resize(rd::formats::kGstRecordCount);
        profile.save_trial(ghost);
        engine.shutdown();
    }
    const auto btz_before = read_all_bytes(prof_dir / "IGN_WIN.BTZ");
    const auto gst_before = read_all_bytes(prof_dir / "GHOSTS/MOOSEJAW.GST");

    rd::enhanced::EnhancedProfileExtension ext(prof_dir);
    std::string err;
    require(ext.load(&err), "enhanced load failed: " + err);
    ext.config().display_mode = rd::enhanced::DisplayMode::borderless;
    ext.config().resolution_mode = rd::enhanced::ResolutionMode::custom;
    ext.config().custom_width = 1365;  // odd -> clamped even 1364
    ext.config().custom_height = 100;  // below min -> clamped 200
    ext.config().aspect_mode = rd::enhanced::AspectMode::aspect_4_3;
    ext.config().hud_scale = rd::enhanced::HudScale::x2;
    ext.config().fps_limit = rd::enhanced::FpsLimit::fps_144;
    ext.config().vsync = rd::enhanced::VsyncMode::adaptive;
    ext.config().interpolation = false;
    ext.config().menu_filter = rd::enhanced::MenuFilter::linear;
    require(ext.save_config(&err), "save enhanced.json failed: " + err);
    require(ext.ensure_ghosts_dir(&err), "ensure enhanced_ghosts failed: " + err);
    require(std::filesystem::is_directory(prof_dir / "enhanced_ghosts"), "enhanced_ghosts missing");

    // Seed unknown future field in enhanced_save.json and verify preservation
    {
        std::ofstream out(ext.save_path());
        out << R"({"schema_version": 1, "future_field": {"flag": true, "v": 42}, "unlocks": {"x": 1}})";
    }
    rd::enhanced::EnhancedProfileExtension reloaded(prof_dir);
    require(reloaded.load(&err), "reload enhanced profile failed: " + err);
    require(reloaded.config().custom_width == 1364 && reloaded.config().custom_height == 200,
            "config sanitization failed");
    require(reloaded.config().fps_limit == rd::enhanced::FpsLimit::fps_144 &&
                reloaded.config().vsync == rd::enhanced::VsyncMode::adaptive &&
                reloaded.config().menu_filter == rd::enhanced::MenuFilter::linear &&
                !reloaded.config().interpolation,
            "config enum round-trip failed");
    reloaded.save_data().custom_content()["new_track"] = "aurora";
    require(reloaded.save_progress(&err), "save enhanced_save.json failed: " + err);

    rd::enhanced::EnhancedProfileExtension reloaded2(prof_dir);
    require(reloaded2.load(&err), "reload2 failed: " + err);
    require(reloaded2.save_data().root().contains("future_field") &&
                reloaded2.save_data().root()["future_field"]["v"] == 42,
            "unknown top-level key lost");
    require(reloaded2.save_data().custom_content()["new_track"] == "aurora",
            "custom_content mutation lost");

    // Verify original shared files are completely untouched
    require(read_all_bytes(prof_dir / "IGN_WIN.BTZ") == btz_before, "IGN_WIN.BTZ modified!");
    require(read_all_bytes(prof_dir / "GHOSTS/MOOSEJAW.GST") == gst_before, "MOOSEJAW.GST modified!");
    std::cout << "  [OK] Unified profile extension (enhanced.json, enhanced_save.json, untouched BTZ/GST)\n";
}

void test_live_dev_assets() {
    std::error_code ec;
    if (!std::filesystem::is_directory("build/port-assets/data", ec)) {
        std::cout << "  [SKIP] build/port-assets/data not present\n";
        return;
    }
    const auto rep = rd::launcher::validate_assets("build/port-assets");
    require(rep.valid, "build/port-assets validation failed");
    require(rep.tracks_found == 7, "expected 7 tracks in build/port-assets");
    require(rep.music_tracks >= 7, "expected >=7 music tracks in build/port-assets");
    require(rep.toc_valid, "expected valid toc.json in build/port-assets");
    std::cout << "  [OK] Live dev assets validation (build/port-assets)\n";
}

void test_tfx_import_and_config(const std::filesystem::path& tmp) {
    namespace fs = std::filesystem;
    const auto src = tmp / "tfx_src";
    for (std::size_t i = 0; i < rd::assets::kTfxGeneralCount; ++i) {
        write_all_bytes(src / "general" / rd::assets::kTfxGeneralNames[i],
                        std::vector<rd::u8>(rd::assets::kTfxGeneralSheetBytes,
                                            static_cast<rd::u8>(10u + i)));
    }
    for (std::size_t t = 0; t < rd::assets::kTfxTrackCount; ++t) {
        const auto& spec = rd::assets::kTfxTrackSpecs[t];
        const std::size_t tiles = ((spec.min_tiles + 3u) / 4u) * 4u;
        write_all_bytes(src / "levels" / spec.dir_name / spec.file_name,
                        std::vector<rd::u8>(tiles * rd::assets::kTfxTileBytes,
                                            static_cast<rd::u8>(50u + t)));
    }
    // Add non-.TFX files that MUST be skipped during import
    write_all_bytes(src / "Ign_3dfx.exe", {'M', 'Z', 0x90, 0x00});
    write_all_bytes(src / "readme_3dfx.txt", {'r', 'e', 'a', 'd'});
    write_all_bytes(src / "info.html", {'<', 'h', '>'});

    const auto dst = tmp / "pref_tfx" / "3dfx";
    const auto imp = rd::launcher::import_tfx_patch(src, dst);
    require(imp.ok && imp.copied_files == 13 && imp.tfx_dir == dst,
            "import_tfx_patch failed: " + imp.error);
    require(rd::assets::validate_tfx_patch(dst).valid, "imported 3dfx dir failed validation");
    require(!fs::exists(dst / "Ign_3dfx.exe"), "Ign_3dfx.exe must not be copied");
    require(!fs::exists(dst / "readme_3dfx.txt"), "readme_3dfx.txt must not be copied");
    require(!fs::exists(dst / "info.html"), "info.html must not be copied");
    require(fs::exists(src / "Ign_3dfx.exe"), "source directory must remain untouched");

    // Failed subsequent import must preserve existing valid dst
    const auto bad_src = tmp / "tfx_incomplete";
    write_all_bytes(bad_src / "general/DIVSPR.TFX", std::vector<rd::u8>(65536u, 1u));
    const auto bad_imp = rd::launcher::import_tfx_patch(bad_src, dst);
    require(!bad_imp.ok, "incomplete TFX import must fail");
    require(rd::assets::validate_tfx_patch(dst).valid, "existing valid TFX dir must be preserved");

    // validate_assets detects optional <assets>/3dfx without requiring it
    const auto assets = tmp / "assets_with_tfx";
    const auto image = tmp / "tfx_base.iso";
    write_all_bytes(image, build_synthetic_iso(false));
    require(rd::launcher::extract_media(image, assets).ok, "extract base iso failed");
    const auto rep_before = rd::launcher::validate_assets(assets);
    require(rep_before.valid && !rep_before.tfx_patch_valid,
            "retail assets should be valid without 3Dfx patch");
    require(rd::launcher::import_tfx_patch(src, assets / "3dfx").ok, "install into assets/3dfx");
    const auto rep_after = rd::launcher::validate_assets(assets);
    require(rep_after.valid && rep_after.tfx_patch_valid && rep_after.tfx_general_found == 6 &&
                rep_after.tfx_tracks_found == 7,
            "validate_assets should detect assets/3dfx");

    // launcher.json round-trip with tfx_dir + backward-compatible legacy JSON without tfx_dir
    const auto cfg_path = tmp / "pref_tfx/launcher.json";
    rd::launcher::LauncherConfig cfg{};
    cfg.assets_dir = assets;
    cfg.tfx_dir = dst;
    cfg.tfx_valid = true;
    cfg.data_valid = true;
    std::string err;
    require(rd::launcher::save_launcher_config(cfg_path, cfg, &err), "save cfg: " + err);
    rd::launcher::LauncherConfig reloaded{};
    require(rd::launcher::load_launcher_config(cfg_path, reloaded, &err), "load cfg: " + err);
    require(reloaded == cfg, "launcher.json tfx round-trip mismatch");

    const auto legacy_path = tmp / "pref_tfx/legacy_launcher.json";
    {
        std::ofstream out(legacy_path);
        out << R"({"schema_version":1,"assets_dir":")" << assets.string()
            << R"(","data_valid":true,"music_tracks":0})";
    }
    rd::launcher::LauncherConfig legacy{};
    require(rd::launcher::load_launcher_config(legacy_path, legacy, &err), "load legacy: " + err);
    require(legacy.assets_dir == assets && legacy.tfx_dir.empty() && !legacy.tfx_valid,
            "legacy launcher.json should default tfx fields cleanly");
    std::cout << "  [OK] 3Dfx .TFX staged import, validation, and launcher.json round-trip\n";
}

} // namespace

int main() {
    try {
        ScopedTempDir tmp("suite");
        test_sha1_and_hashes();
        test_iso_extraction(tmp.path);
        test_cue_bin_and_cd_audio(tmp.path);
        test_gog_folder_and_ins(tmp.path);
        test_mounted_dir_and_missing_innoextract(tmp.path);
        test_launcher_config_roundtrip(tmp.path);
        test_installation_switch(tmp.path);
        test_launch_paths(tmp.path);
        test_unified_profile_extension(tmp.path);
        test_tfx_import_and_config(tmp.path);
        test_live_dev_assets();
        std::cout << "rd_launcher_tests: ALL PASSED\n";
        return 0;
    } catch (const std::exception& e) {
        std::cerr << "rd_launcher_tests FAILED: " << e.what() << '\n';
        return 1;
    }
}
