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
    std::uint8_t selected;
    bool loading;
};

constexpr std::uint8_t noAction = UINT8_MAX;
extern "C" ActionList power_actions(SessionCapabilities session, bool preview, std::uint8_t previous, bool selectDefault);
extern "C" std::uint8_t power_confirm(SessionCapabilities session, bool preview, std::uint8_t requested);
