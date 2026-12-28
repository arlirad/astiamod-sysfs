#pragma once

#include <cstddef>
#include <cstdint>

namespace sysfs_model {
enum class value_kind : std::uint8_t {
    u32,
    u64,
    boolean,
    string,
};

struct leaf {
    const char* path;
    value_kind kind;
    std::uint16_t mode;
    std::uint32_t uid;
    std::uint32_t gid;
};

bool dotted_path(const char* path, char* out, std::size_t capacity);
bool child_name(const char* dotted, const char* directory, char* out, std::size_t capacity,
                bool& directory_child);
bool format_scalar(value_kind kind, std::uint64_t value, char* out, std::size_t capacity,
                   std::size_t& length);
bool parse_scalar(value_kind kind, const char* text, std::size_t length, std::uint64_t& value);
bool access_allowed(std::uint16_t mode, std::uint32_t owner, std::uint32_t group,
                    std::uint32_t caller_uid, std::uint32_t caller_gid, bool write);
} // namespace sysfs_model
