// SPDX-FileCopyrightText: Copyright 2026 KARichii
// SPDX-License-Identifier: GPL-3.0-or-later

#include <algorithm>
#include <array>
#include <atomic>
#include <cstring>
#include <memory>
#include <mutex>
#include <random>

#include "common/logging.h"
#include "common/settings.h"
#include "core/core.h"
#include "core/hle/kernel/k_process.h"
#include "core/kariders_debug_session.h"
#include "core/memory.h"
#include "network/network.h"
#include "network/room_member.h"

namespace Core::KaridersDebugMenu {

namespace {

#include "core/kariders_debug_patch.inc"

std::mutex session_mutex;
std::unique_ptr<Menu> session;
std::atomic_bool running{};

bool InRoom() {
    const auto member = Network::GetRoomMember().lock();
    return member && member->IsConnected();
}

u32 RandomBelow(u32 count) {
    static std::minstd_rand engine{std::random_device{}()};
    return std::uniform_int_distribution<u32>{0, count - 1}(engine);
}

} // Anonymous namespace

u32 RoomBehindMain(u64 image_size, std::string_view build_id) {
    return build_id.starts_with(PatchBuildId) && image_size == CodeOffset ? CodeRoom : 0;
}

std::optional<u64> PatchMain(std::span<u8> image, std::string_view build_id) {
    if (!build_id.starts_with(PatchBuildId)) {
        LOG_WARNING(Loader, "KARiders debug menu: needs version 1.3.3, not build {}", build_id);
        return std::nullopt;
    }
    const auto fits = [&](u64 offset, u64 size) {
        return size <= image.size() && offset <= image.size() - size;
    };
    if (!fits(HookOffset, sizeof(u32)) || !fits(CodeOffset, sizeof(PatchCode)) ||
        !fits(MailboxOffset, MailboxSize)) {
        LOG_ERROR(Loader, "KARiders debug menu: main is too small");
        return std::nullopt;
    }
    const auto empty = [&](u64 offset, u64 size) {
        return std::ranges::all_of(image.subspan(offset, size), [](u8 byte) { return byte == 0; });
    };
    u32 hook;
    std::memcpy(&hook, image.data() + HookOffset, sizeof(hook));
    if (hook != HookOld || !empty(CodeOffset, sizeof(PatchCode)) ||
        !empty(MailboxOffset, MailboxSize)) {
        LOG_ERROR(Loader,
                  "KARiders debug menu: another change is in its place, left out (call {:08X})",
                  hook);
        return std::nullopt;
    }
    std::memcpy(image.data() + CodeOffset, PatchCode, sizeof(PatchCode));
    std::memcpy(image.data() + HookOffset, &HookNew, sizeof(HookNew));
    LOG_INFO(Loader, "KARiders debug menu: game side in place ({} bytes)", sizeof(PatchCode));
    return MailboxOffset;
}

void Start(System& system, u64 mailbox_address) {
    const auto memory = [&system, mailbox_address](u32 offset, std::size_t size) {
        auto* const process = system.ApplicationProcess();
        const u64 address = mailbox_address + offset;
        return process != nullptr && process->GetMemory().IsValidVirtualAddressRange(address, size)
                   ? std::pair{&process->GetMemory(), address}
                   : std::pair{static_cast<Memory::Memory*>(nullptr), address};
    };
    std::scoped_lock lock{session_mutex};
    session = std::make_unique<Menu>(
        MailboxAccess{[memory](u32 offset, std::span<u8> out) {
                          const auto [target, address] = memory(offset, out.size());
                          return target && target->ReadBlock(address, out.data(), out.size());
                      },
                      [memory](u32 offset, std::span<const u8> in) {
                          const auto [target, address] = memory(offset, in.size());
                          return target && target->WriteBlock(address, in.data(), in.size());
                      }},
        InRoom, RandomBelow);
    running = true;
}

void Stop() {
    running = false;
    std::scoped_lock lock{session_mutex};
    session.reset();
}

u64 FilterButtons(u64 held) {
    if (!running.load(std::memory_order_relaxed)) {
        return held;
    }
    std::scoped_lock lock{session_mutex};
    if (!session) {
        return held;
    }
    // The switch works while the game runs; what the patch adds does nothing without requests.
    return Settings::values.kariders_debug_menu.GetValue() ? session->Update(held, Clock::now())
                                                           : session->Rest(held);
}

std::optional<Line> CurrentText() {
    if (!running.load(std::memory_order_relaxed)) {
        return std::nullopt;
    }
    std::scoped_lock lock{session_mutex};
    return session ? session->Text() : std::nullopt;
}

} // namespace Core::KaridersDebugMenu
