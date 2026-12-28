#include "../src/sysfs_model.hpp"

#include <cassert>
#include <cstdint>
#include <cstring>

int main() {
    char path[128]{};

    assert(sysfs_model::dotted_path("/proc/max_threads", path, sizeof path));
    assert(std::strcmp(path, "proc.max_threads") == 0);
    assert(!sysfs_model::dotted_path("/proc//bad", path, sizeof path));

    char child[64]{};
    bool is_directory = false;

    assert(sysfs_model::child_name("proc.max_threads", "/", child, sizeof child, is_directory));
    assert(std::strcmp(child, "proc") == 0);
    assert(is_directory);
    assert(sysfs_model::child_name("proc.max_threads", "/proc", child, sizeof child, is_directory));
    assert(std::strcmp(child, "max_threads") == 0);
    assert(!is_directory);

    std::size_t length = 0;

    assert(
        sysfs_model::format_scalar(sysfs_model::value_kind::u64, 1234, path, sizeof path, length));
    assert(length == 4 && std::strcmp(path, "1234") == 0);

    std::uint64_t value = 0;

    assert(sysfs_model::parse_scalar(sysfs_model::value_kind::boolean, "true", 4, value));
    assert(value == 1);
    assert(!sysfs_model::parse_scalar(sysfs_model::value_kind::u32, "4294967296", 10, value));

    assert(sysfs_model::access_allowed(0644, 10, 20, 10, 99, true));
    assert(!sysfs_model::access_allowed(0644, 10, 20, 11, 99, true));
    assert(sysfs_model::access_allowed(0644, 10, 20, 11, 99, false));
    assert(sysfs_model::access_allowed(0000, 10, 20, 0, 0, true));
}
