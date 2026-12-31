#ifndef RD_MOD_TOOLS_TRACK_SERIALIZERS_HPP
#define RD_MOD_TOOLS_TRACK_SERIALIZERS_HPP

#include <rd/core/formats/track_formats.hpp>
#include <rd/core/types.hpp>
#include <rd/mod_tools/editable_track.hpp>

#include <span>
#include <vector>

namespace rd::mod_tools {

std::vector<u8> save_msh_file(std::span<const formats::MshSubmesh> submeshes,
                              std::vector<i32>& out_dword_offsets);

std::vector<u8> save_plc_file(const EditableTrackDocument& doc,
                              std::span<const i32> submesh_dword_offsets);

std::vector<u8> save_tri_file(std::span<const formats::TriChunk> chunks);

std::vector<u8> save_pos_file(u32 plc_object_count, std::span<const formats::PosTrack> tracks);

} // namespace rd::mod_tools

#endif // RD_MOD_TOOLS_TRACK_SERIALIZERS_HPP
