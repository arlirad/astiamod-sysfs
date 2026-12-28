#include "sysfs.hpp"

#include <astia/api/aio.h>
#include <astia/api/errno.h>
#include <astia/fs/namespace.hpp>
#include <astia/sysvars.hpp>

#include "sysfs_model.hpp"

namespace astia::sysfs {
namespace {
constexpr u32 value_capacity = sysvars::string_capacity_max;

u64 path_inode(const char* path) {
    u64 hash = 0xcbf29ce484222325ull;

    for (usz i = 0; path != nullptr && path[i] != '\0'; ++i) {
        hash ^= static_cast<u8>(path[i]);
        hash *= 0x100000001b3ull;
    }

    return hash | (u64{1} << 63);
}

bool read_access(u32 flags) { return (flags & ASTIA_AIO_O_ACCMODE) != ASTIA_AIO_O_WRONLY; }

bool write_access(u32 flags) {
    const u32 access = flags & ASTIA_AIO_O_ACCMODE;

    return access == ASTIA_AIO_O_WRONLY || access == ASTIA_AIO_O_RDWR;
}

void trim_newline(const char*& text, usz& length) {
    if (length != 0 && text[length - 1] == '\n')
        --length;
}

struct child_scan {
    const char* directory;
    u64 wanted;
    u64 seen = 0;
    char* name;
    u32 capacity;
    fs::file_type* type;
    u64* inode;
    bool found = false;
};

bool less_path(const char* left, const char* right) {
    usz index = 0;

    while (left[index] != '\0' && right[index] != '\0') {
        if (left[index] != right[index])
            return left[index] < right[index];

        ++index;
    }

    return left[index] == '\0' && right[index] != '\0';
}

bool has_earlier(const sysvars::leaf& candidate, const char* directory, const char* child) {
    for (const auto& entry : sysvars::all()) {
        if (&entry == &candidate)
            continue;

        char candidate_child[sysvars::path_capacity]{};
        bool directory_child = false;

        if (!sysfs_model::child_name(entry.path, directory, candidate_child, sizeof candidate_child,
                                     directory_child))
            continue;

        if (less_path(entry.path, candidate.path) && __builtin_strcmp(candidate_child, child) == 0)
            return true;
    }

    return false;
}

void visit_child(const sysvars::leaf& entry, void* opaque) {
    auto& scan = *static_cast<child_scan*>(opaque);

    if (scan.found)
        return;

    char child[sysvars::path_capacity]{};
    bool directory_child = false;

    if (!sysfs_model::child_name(entry.path, scan.directory, child, sizeof child, directory_child))
        return;

    if (has_earlier(entry, scan.directory, child))
        return;

    if (scan.seen++ != scan.wanted)
        return;

    if (static_cast<u32>(__builtin_strlen(child) + 1) > scan.capacity)
        return;

    for (u32 i = 0; child[i] != '\0'; ++i) {
        scan.name[i] = child[i];
    }

    scan.name[__builtin_strlen(child)] = '\0';
    *scan.type = directory_child ? fs::file_type::directory : fs::file_type::regular;

    if (scan.inode != nullptr)
        *scan.inode = path_inode(entry.path);

    scan.found = true;
}

bool path_is_directory(const char* path) {
    if (path == nullptr || path[0] != '/')
        return false;

    if (path[1] == '\0')
        return true;

    struct state {
        const char* path;
        bool found = false;
    } state{path};

    for (const auto& entry : sysvars::all()) {
        char child[sysvars::path_capacity]{};
        bool directory_child = false;

        if (sysfs_model::child_name(entry.path, state.path, child, sizeof child, directory_child))
            state.found = true;
    }

    return state.found;
}

optional<sysvars::leaf> lookup_leaf(const char* path, char* dotted, u32 capacity) {
    if (!sysfs_model::dotted_path(path, dotted, capacity))
        return {};

    return sysvars::find(dotted);
}
} // namespace

file::file(const sysvars::leaf& entry, const char* dotted_path)
    : _entry(entry), _inode(path_inode(dotted_path)) {}

core::task<i64> file::readv(span<const fs::buffer> buffers, u64 offset, core::cltoken token,
                            bool nonblock) {
    (void)nonblock;

    if (token.canceled())
        co_return -ECANCELED;

    char value[value_capacity]{};
    usz length = 0;
    u64 scalar = 0;
    bool loaded = false;

    if (_entry.type == sysvars::kind::string)
        loaded = sysvars::load_string(_entry, span<char>(value, sizeof value), length);
    else if (sysvars::load(_entry, scalar))
        loaded = sysfs_model::format_scalar(static_cast<sysfs_model::value_kind>(_entry.type),
                                            scalar, value, sizeof value, length);

    if (!loaded)
        co_return -EIO;

    if (offset >= length)
        co_return 0;

    usz copied = 0;

    for (usz buffer_index = 0; buffer_index < buffers.size(); ++buffer_index) {
        const auto& buffer = buffers[buffer_index];

        if (buffer.data == nullptr)
            co_return -EFAULT;

        const usz available = length - static_cast<usz>(offset) - copied;
        const usz amount = buffer.length < available ? buffer.length : available;

        for (usz i = 0; i < amount; ++i) {
            static_cast<char*>(buffer.data)[i] = value[static_cast<usz>(offset) + copied + i];
        }

        copied += amount;

        if (copied == length - static_cast<usz>(offset))
            break;
    }

    co_return static_cast<i64>(copied);
}

core::task<i64> file::writev(span<const fs::buffer> buffers, u64 offset, core::cltoken token,
                             bool nonblock) {
    (void)nonblock;

    if (token.canceled())
        co_return -ECANCELED;

    if (offset != 0)
        co_return -EINVAL;

    char value[value_capacity]{};
    usz length = 0;

    for (usz buffer_index = 0; buffer_index < buffers.size(); ++buffer_index) {
        const auto& buffer = buffers[buffer_index];

        if (buffer.data == nullptr || length + buffer.length >= sizeof value)
            co_return -E2BIG;

        const auto* source = static_cast<const char*>(buffer.data);

        for (usz i = 0; i < buffer.length; ++i) {
            value[length++] = source[i];
        }
    }

    trim_newline(reinterpret_cast<const char*&>(value), length);

    if (_entry.type == sysvars::kind::string) {
        if (!sysvars::store_string(_entry, span<const char>(value, length)))
            co_return -EINVAL;
    } else {
        std::uint64_t parsed = 0;

        if (!sysfs_model::parse_scalar(static_cast<sysfs_model::value_kind>(_entry.type), value,
                                       length, parsed) ||
            !sysvars::store(_entry, parsed))
            co_return -EINVAL;
    }

    co_return static_cast<i64>(length);
}

mm::shptr<fs::open_file> mount::open_sync(const char* path, u32 flags, long* error) {
    char dotted[sysvars::path_capacity]{};

    const auto entry = lookup_leaf(path, dotted, sizeof dotted);
    if (!entry) {
        if (error != nullptr)
            *error = path_is_directory(path) ? -EISDIR : -ENOENT;

        return {};
    }

    const bool readable = read_access(flags);
    const bool writable = write_access(flags);

    const fs::file_mode mode(fs::file_type::regular, fs::file_permissions(entry.value.mode));

    if ((readable && !fs::caller_can_access(mode, uid_t{entry.value.uid}, gid_t{entry.value.gid},
                                            fs::permission_bits::read)) ||
        (writable && !fs::caller_can_access(mode, uid_t{entry.value.uid}, gid_t{entry.value.gid},
                                            fs::permission_bits::write))) {
        if (error != nullptr)
            *error = -EACCES;

        return {};
    }

    auto node = mm::share<sysfs::file>(entry.value, dotted);
    if (!node) {
        if (error != nullptr)
            *error = -ENOMEM;

        return {};
    }

    return mm::share<fs::open_file>(node, flags);
}

long mount::read_directory_sync(const char* path, u64 index, char* name, u32 capacity,
                                fs::file_type* type, u64* inode) {
    if (!path_is_directory(path))
        return -ENOENT;

    child_scan scan{path, index, 0, name, capacity, type, inode};

    for (const auto& entry : sysvars::all()) {
        visit_child(entry, &scan);
    }

    return scan.found ? 1 : 0;
}

fs::file_type mount::node_type_sync(const char* path) const {
    char dotted[sysvars::path_capacity]{};

    if (lookup_leaf(path, dotted, sizeof dotted))
        return fs::file_type::regular;

    return path_is_directory(path) ? fs::file_type::directory : fs::file_type::unknown;
}

fs::file_mode mount::node_mode(const char* path) const {
    char dotted[sysvars::path_capacity]{};

    const auto entry = lookup_leaf(path, dotted, sizeof dotted);

    return entry ? fs::file_mode(fs::file_type::regular, fs::file_permissions(entry.value.mode))
                 : fs::file_mode(fs::file_type::directory, fs::file_permissions(0755));
}

u64 mount::node_inode(const char* path) const { return path_inode(path); }

uid_t mount::node_uid(const char* path) const {
    char dotted[sysvars::path_capacity]{};

    const auto entry = lookup_leaf(path, dotted, sizeof dotted);

    return entry ? uid_t{entry.value.uid} : uid_t{0};
}

gid_t mount::node_gid(const char* path) const {
    char dotted[sysvars::path_capacity]{};

    const auto entry = lookup_leaf(path, dotted, sizeof dotted);

    return entry ? gid_t{entry.value.gid} : gid_t{0};
}
} // namespace astia::sysfs
