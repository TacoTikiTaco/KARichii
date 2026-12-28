// SPDX-FileCopyrightText: Copyright 2026 KARichii
// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include <chrono>
#include <functional>
#include <mutex>
#include <optional>
#include <span>
#include <string>
#include <string_view>

#include "common/common_types.h"

/// The City Trial debug menu for Kirby Air Riders, modelled on the one in Kirby Air Ride: one text
/// box, D-pad Down turns the pages, and on a page L is held for everything else. This half reads
/// the controller, keeps the text and asks; a small patch in the game (see `Patch`) does the asked
/// thing on the game's own thread. Nothing here draws, so it runs and logs in the command line
/// program too.
namespace Core::KaridersDebugMenu {

using Clock = std::chrono::steady_clock;

/// The controller bits the menu uses, the same as Core::HID::NpadButton.
namespace Button {
constexpr u64 A = 1U << 0;
constexpr u64 B = 1U << 1;
constexpr u64 X = 1U << 2;
constexpr u64 Y = 1U << 3;
constexpr u64 L = 1U << 6;
constexpr u64 R = 1U << 7;
constexpr u64 ZL = 1U << 8;
constexpr u64 ZR = 1U << 9;
constexpr u64 Left = 1U << 12;
constexpr u64 Up = 1U << 13;
constexpr u64 Right = 1U << 14;
constexpr u64 Down = 1U << 15;
constexpr u64 AnyL = L | ZL;
constexpr u64 AnyR = R | ZR;
constexpr u64 Pad = Left | Up | Right | Down;
} // namespace Button

enum class Command : u32 {
    SpawnItem = 1,
    Give = 2, ///< an ability or a held item, in place of whatever the rider has of the two
    ChangeStat = 3,
    SpawnMachine = 5,
    Spit = 9, ///< whatever the rider has goes, and he spits a star
};

struct Request {
    Command command;
    u32 kind;
    s32 amount = 1;
    u32 place = 0;
    bool operator==(const Request&) const = default;
};

/// What the box shows: a name at the left end and, on the item page, a word at the right end.
struct Line {
    std::string left;
    std::string right;
    bool operator==(const Line&) const = default;
};

/// Kirby Air Ride's button repeat: the first after 45 frames, then one every 8, and any change of
/// the held buttons starts over.
class Repeater {
public:
    /// The buttons that act now, given those held.
    u64 Step(u64 held, Clock::time_point now);

private:
    u64 last = 0;
    Clock::time_point next{};
};

/// Pages, tools and values. Knows nothing about memory or time.
class Pages {
public:
    static constexpr int PlayerTools = 1;
    static constexpr int ItemSpawner = 4;
    enum Tool { Ability, Stat, PowerUp, Machine, ToolCount };

    explicit Pages(std::function<u32(u32)> random_) : random{std::move(random_)} {}

    void NextPage();
    void Close() {
        page = 0;
    }
    int Page() const {
        return page;
    }
    /// `pressed` acts while L is held; returns what the game is asked to do.
    std::optional<Request> Press(u64 pressed);
    std::optional<Line> Text() const;

private:
    std::function<u32(u32)> random;
    int page = 0;
    int tool = Ability;
    int value[ToolCount]{};
    int item = 0;
};

/// The mailbox in the game's memory, as offsets from its start.
namespace Mail {
constexpr u32 MagicValue = 0x4D44414B; // "KADM"
constexpr u32 Magic = 0x00;
constexpr u32 Heartbeat = 0x04;
constexpr u32 Status = 0x08;
constexpr u32 Request = 0x0C;
constexpr u32 Command = 0x10; // then kind, amount
constexpr u32 Done = 0x1C;
constexpr u32 Result = 0x20;
constexpr u32 Place = 0x24; // then style, seat
constexpr u32 StillTrying = 0x64; ///< frames the game side goes on trying after it said done
constexpr u32 InCity = 1U << 0;
constexpr u32 Online = 1U << 1;
constexpr u32 OnMachine = 1U << 2;
} // namespace Mail

struct MailboxAccess {
    std::function<bool(u32 offset, std::span<u8> out)> read;
    std::function<bool(u32 offset, std::span<const u8> in)> write;
};

class Menu {
public:
    Menu(MailboxAccess memory_, std::function<bool()> in_room_, std::function<u32(u32)> random_);

    /// Takes the buttons player 1 holds and returns the ones the game may see.
    u64 Update(u64 held, Clock::time_point now);
    /// In place of Update while the player has the menu switched off: closes the page and drops an
    /// open request. A button the menu took stays hidden from the game until it is let go.
    u64 Rest(u64 held);
    /// Nothing while no page is open. Safe from any thread.
    std::optional<Line> Text() const;

private:
    bool GameListens(Clock::time_point now);
    void Send(const Request& request, Clock::time_point now);
    void CollectAnswer(Clock::time_point now);
    void WatchTries(Clock::time_point now);
    void TakeBack();
    void Say(std::string_view text, Clock::time_point now);

    MailboxAccess memory;
    std::function<bool()> in_room;
    Pages pages;
    Repeater repeater;
    u64 last_held = 0;
    u64 kept = 0; ///< held buttons the game does not see until they are let go
    u32 heartbeat = 0;
    Clock::time_point last_beat{};
    bool beating = false;
    bool resting = false; ///< switched off by the player
    std::optional<Request> waiting;
    u32 waiting_number = 0;
    u32 sent_at = 0; ///< in heartbeats
    bool trying = false; ///< done, but the rider may not have it yet
    std::optional<u32> tries_over; ///< the heartbeat at which the tries were first seen over
    std::string message;
    Clock::time_point message_until{};
    mutable std::mutex text_mutex;
    std::optional<Line> text;
};

/// The names the box shows; empty past the end.
std::string_view AbilityName(int index);
std::string_view StatName(int index);
std::string_view PowerUpName(int index);
std::string_view MachineName(int index);
std::string_view ItemName(int kind);

} // namespace Core::KaridersDebugMenu
