#pragma once

#include <cstdint>

// Value-only interface to rust/src/lib.rs, used on the Qt GUI thread.
enum class PowerAction : std::uint8_t { Shutdown, Restart, Suspend, Hibernate, Lock, Logout };

struct SessionCapabilities {
    bool ready, loading;
    bool shutdown, restart, suspend, hibernate, lock, logout;
};

struct ActionList {
    std::uint8_t ids[6];
    std::uint8_t count;
    bool loading;
};

extern "C" ActionList power_actions(SessionCapabilities session);
