#pragma once

#include <astia/fs/filesystem.hpp>
#include <astia/fs/mount.hpp>
#include <astia/sysvars.hpp>

namespace astia::sysfs {
class file final : public fs::file, public fs::readable, public fs::writable {
  public:
    file(const sysvars::leaf& entry, const char* dotted_path);

    optional<fs::readable&> as_readable() override { return static_cast<fs::readable&>(*this); }

    optional<fs::writable&> as_writable() override { return static_cast<fs::writable&>(*this); }

    core::task<i64> readv(span<const fs::buffer> buffers, u64 offset, core::cltoken token,
                          bool nonblock) override;
    core::task<i64> writev(span<const fs::buffer> buffers, u64 offset, core::cltoken token,
                           bool nonblock) override;

    fs::file_mode mode() const override {
        return fs::file_mode(fs::file_type::regular, fs::file_permissions(_entry.mode));
    }

    uid_t uid() const override { return uid_t{_entry.uid}; }

    gid_t gid() const override { return gid_t{_entry.gid}; }

    u64 inode() const override { return _inode; }

  private:
    sysvars::leaf _entry{};
    u64 _inode = 0;
};

class mount final : public fs::mount {
  public:
    mm::shptr<fs::open_file> open_sync(const char* path, u32 flags, long* error = nullptr) override;
    long read_directory_sync(const char* path, u64 index, char* name, u32 capacity,
                             fs::file_type* type, u64* inode) override;
    fs::file_type node_type_sync(const char* path) const override;
    fs::file_mode node_mode(const char* path) const override;
    u64 node_inode(const char* path) const override;
    uid_t node_uid(const char* path) const override;
    gid_t node_gid(const char* path) const override;
};

class filesystem final : public fs::filesystem {
  public:
    const char* name() const override { return "sysfs"; }

    fs::mount* mount(const char* source) const override {
        if (source != nullptr && source[0] != '\0')
            return nullptr;

        return new sysfs::mount;
    }
};
} // namespace astia::sysfs
