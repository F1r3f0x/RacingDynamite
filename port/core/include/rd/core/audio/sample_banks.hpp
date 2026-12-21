#pragma once
#include <memory>
#include <rd/core/formats/audio_formats.hpp>

namespace rd::audio {
// Each menu or race owns its bank table. A voice retains its sample across
// slot replacement and releases the PCM when the voice retires.
class SampleBanks {
  public:
    using Sample = std::shared_ptr<const formats::SoundSampleData>;
    SampleBanks();
    ~SampleBanks();
    SampleBanks(SampleBanks&&) noexcept;
    SampleBanks& operator=(SampleBanks&&) noexcept;

    bool load_bank(const hal::IFileSystem&, std::string_view path, int bank);
    bool load_group(const hal::IFileSystem&, std::string_view path, int bank, int group);
    bool store(int bank, int group, int slot, Sample sample);
    Sample get(int bank, int group, int slot) const;
    bool erase(int bank, int group, int slot);
    bool erase_group(int bank, int group);
    bool erase_bank(int bank);
    bool reset_bank(int bank);
    bool reset_group(int bank, int group);
    void clear();

  private:
    struct Storage;
    std::unique_ptr<Storage> storage_;
    Storage& storage();
};
} // namespace rd::audio
