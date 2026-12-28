#include <astia/api/errno.h>
#include <astia/core/task.hpp>
#include <astia/error.hpp>
#include <astia/log.hpp>
#include <astia/module.hpp>

#include "sysfs.hpp"

namespace {
using logs = astia::log::context<"sysfs">;
astia::fs::filesystem_registration registration;
astia::sysfs::filesystem instance;
} // namespace

astia::core::task<void> module_main() {
    if (registration.valid()) {
        logs::error("already loaded");

        co_return astia::error_t::eexist;
    }

    if (astia::fs::register_type(&instance, registration) != 0) {
        logs::error("filesystem registration failed");

        co_return astia::error_t::eio;
    }

    logs::info("ready");

    co_return astia::error_t::enone;
}

[[gnu::destructor]] void sysfs_module_fini() {
    if (registration.valid() && astia::fs::unregister_type(registration) != 0)
        (void)astia::module::make_resident();
}
