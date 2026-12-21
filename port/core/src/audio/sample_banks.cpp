#include <rd/core/audio/sample_banks.hpp>
#include <cstdlib>

namespace rd::audio {
namespace {
bool valid(int bank, int group = 0, int slot = 0) {
    return unsigned(bank) < 8 && unsigned(group) < 128 && unsigned(slot) < 16;
}
} // namespace

struct SampleBanks::Storage {
    using SoundSample = Sample;
    SoundSample*** g_soundSampleBanks[8];
#include "sample_banks.inc"
    Storage() { Audio_InitSampleBanks(); }
    ~Storage() { Audio_FreeAllSampleBanks(); }
};

SampleBanks::SampleBanks() = default;
SampleBanks::~SampleBanks() = default;
SampleBanks::SampleBanks(SampleBanks&&) noexcept = default;
SampleBanks& SampleBanks::operator=(SampleBanks&&) noexcept = default;

SampleBanks::Storage& SampleBanks::storage() {
    if (!storage_) storage_ = std::make_unique<Storage>();
    return *storage_;
}

bool SampleBanks::store(int bank, int group, int slot, Sample sample) {
    if (!valid(bank, group, slot) || !sample) return false;
    auto entry = std::make_unique<Sample>(std::move(sample));
    if (!storage().Audio_StoreSample(bank, group, slot, entry.get())) return false;
    entry.release();
    return true;
}

SampleBanks::Sample SampleBanks::get(int bank, int group, int slot) const {
    if (!storage_ || !valid(bank, group, slot)) return {};
    auto* entry = storage_->Audio_GetSample(bank, group, slot);
    return entry ? *entry : Sample{};
}

bool SampleBanks::erase(int bank, int group, int slot) {
    return storage_ && storage_->Audio_FreeSampleEntry(bank, group, slot);
}
bool SampleBanks::erase_group(int bank, int group) {
    return storage_ && storage_->Audio_FreeSampleBankGroup(bank, group);
}
bool SampleBanks::erase_bank(int bank) {
    return storage_ && storage_->Audio_FreeSampleBank(bank);
}
bool SampleBanks::reset_bank(int bank) {
    return valid(bank) && storage().Audio_InitOrResetSampleBank(bank);
}
bool SampleBanks::reset_group(int bank, int group) {
    return valid(bank, group) && storage().Audio_InitOrResetSampleGroup(bank, group);
}
void SampleBanks::clear() {
    if (storage_) storage_->Audio_FreeAllSampleBanks();
}

bool SampleBanks::load_bank(const hal::IFileSystem& fs, std::string_view path, int bank) {
    if (!valid(bank)) return false;
    erase_bank(bank);
    std::vector<formats::SoundBankGroup> groups;
    if (!formats::load_sample_bank(fs, path, groups)) return false;
    for (auto& group : groups) {
        // Audio_LoadSampleBank continues after a child error. A second
        // directory with the same numeric prefix replaces the entire group.
        if (!valid(bank, group.group_index)) continue;
        erase_group(bank, group.group_index);
        for (auto& entry : group.samples) {
            auto sample = std::make_shared<formats::SoundSampleData>(std::move(entry.sample));
            if (!store(bank, group.group_index, entry.slot_index, std::move(sample))) break;
        }
    }
    return true;
}

bool SampleBanks::load_group(const hal::IFileSystem& fs, std::string_view path, int bank, int group) {
    if (!valid(bank, group)) return false;
    erase_group(bank, group);
    std::vector<formats::SoundGroupEntry> entries;
    if (!formats::load_sample_group(fs, path, entries)) return false;
    for (auto& e : entries) {
        auto sample = std::make_shared<formats::SoundSampleData>(std::move(e.sample));
        if (!store(bank, group, e.slot_index, std::move(sample))) return false;
    }
    return true;
}
} // namespace rd::audio
