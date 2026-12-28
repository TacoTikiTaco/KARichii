// SPDX-FileCopyrightText: Copyright 2026 KARichii
// SPDX-License-Identifier: GPL-3.0-or-later

#include <algorithm>
#include <array>
#include <cstring>
#include <utility>

#include "common/logging.h"
#include "core/kariders_debug_menu.h"

namespace Core::KaridersDebugMenu {

namespace {

using namespace std::chrono_literals;
using namespace std::string_view_literals;

constexpr auto Frame = std::chrono::duration_cast<Clock::duration>(1s) / 60;
constexpr auto RepeatStart = Frame * 45;
constexpr auto RepeatInterval = Frame * 8;
constexpr auto HeartbeatTimeout = 500ms;
/// An answer is late after this many of the game's own frames; it can stand still for seconds in
/// one while it builds what it shows for the first time.
constexpr u32 AnswerFrames = 60;
/// A request the game has not looked at for this long is taken back, or the next match would do it.
constexpr auto RequestLife = 30s;
constexpr auto MessageTime = 1500ms;

struct Named {
    std::string_view name;
    u32 kind;
};

constexpr u32 FirstAbility = 39;
constexpr u32 AbilityCount = 17;
constexpr u32 NoKind = 0xFFFFFFFF;
constexpr u32 AnyAbility = 0xFFFFFFFE;

// Kirby Air Ride's order, then the abilities that are new in Kirby Air Riders.
constexpr std::array Abilities{
    Named{"NONE", NoKind}, Named{"FIRE", 40},    Named{"WHEEL", 43},           Named{"SLEEP", 42},
    Named{"SWORD", 45},    Named{"BOMB", 39},    Named{"PLASMA", 44},          Named{"NEEDLE", 46},
    Named{"MIKE", 47},     Named{"FREEZE", 41},  Named{"JETTER", 48},          Named{"UFO", 49},
    Named{"DRILL", 50},    Named{"BALL", 51},    Named{"FLASH", 52},           Named{"CUTTER", 53},
    Named{"MISSILE", 54},  Named{"FIGHTER", 55}, Named{"SHUFFLE", AnyAbility},
};

// The order of the game's patch counters, the same in both games. ALL is the game side's number 9.
constexpr std::array Stats{
    "WEIGHT"sv, "ACCEL"sv,  "SPEEDMAX"sv, "TURN"sv,  "CHARGE"sv,
    "FLY"sv,    "ATTACK"sv, "DEFENSE"sv,  "HPMAX"sv, "ALL"sv,
};

// The items a rider can hold; Kirby Air Ride's four come first.
constexpr std::array<u32, 18> PowerUps{110, 112, 113, 111, 114, 115, 116, 117, 118,
                                       119, 120, 121, 122, 123, 124, 125, 126, 127};

// Never add 29: when something that is no rider hits it, a bomb or another machine, the game takes
// the attacker for a rider and crashes (main+0x3e91d34, version 1.3.3).
constexpr std::array Machines{
    Named{"WARP", 0},     Named{"LIGHT", 1},  Named{"WING", 2},     Named{"DEVIL", 3},
    Named{"WAGON", 4},    Named{"SLICK", 5},  Named{"FORMULA", 6},  Named{"HEAVY", 7},
    Named{"ROCKET", 8},   Named{"RUINS", 9},  Named{"TURBO", 10},   Named{"JET", 11},
    Named{"BIKE", 12},    Named{"REX", 13},   Named{"SCOOTER", 14}, Named{"HOP", 15},
    Named{"VAMPIRE", 16}, Named{"PAPER", 17}, Named{"CHARIOT", 18}, Named{"BATTLE", 19},
    Named{"TANK", 20},    Named{"BULL", 21},  Named{"TFORM", 22},   Named{"TFORM_2", 23},
    Named{"DRAGOON", 24}, Named{"HYDRA", 25}, Named{"LEO", 26},     Named{"GIGANTES", 27},
    Named{"FLIGHT", 30},
};

// Item kinds 0 to 152: Kirby Air Ride's names where the item is the same, else the game's own.
constexpr std::array Items = std::to_array<std::string_view>({
    "BOX_BLUE",
    "BOX_GREEN",
    "BOX_RED",
    "BOX_RARE",
    "BOX_FAKE",
    "BOX_EXPLOSION",
    "SANDBAG",
    "SPEED_UP",
    "SPEED_DOWN",
    "MAX_SPEED_UP",
    "MAX_SPEED_DOWN",
    "ATTACK_UP",
    "ATTACK_DOWN",
    "DEFENSE_UP",
    "DEFENSE_DOWN",
    "TURN_UP",
    "TURN_DOWN",
    "FLY_UP",
    "FLY_DOWN",
    "CHARGE_UP",
    "CHARGE_DOWN",
    "WEIGHT_UP",
    "WEIGHT_DOWN",
    "MAXHP_UP",
    "ALL_UP",
    "MACH_SPEED",
    "SPEED_DOWN_T",
    "MACH_ATTACK",
    "MACH_GUARD",
    "SUPER_CHARGE",
    "CHARGE_CUT",
    "CHARGE_MAX",
    "CANDY",
    "SCALE_DOWN",
    "SCALE_UP",
    "SPECIAL_UP",
    "PROPHECY_BOOK",
    "ITEM_CATCHER",
    "SMOKE",
    "BOMB_COPY",
    "FIRE_COPY",
    "FREEZE_COPY",
    "SLEEP_COPY",
    "WHEEL_COPY",
    "PLASMA_COPY",
    "SWORD_COPY",
    "NEEDLE_COPY",
    "MIKE_COPY",
    "JETTER_COPY",
    "UFO_COPY",
    "DRILL_COPY",
    "BALL_COPY",
    "FLASH_COPY",
    "CUTTER_COPY",
    "MISSILE_COPY",
    "FIGHTER_COPY",
    "SHUFFLE_COPY_A",
    "SHUFFLE_COPY_B",
    "SHUFFLE_COPY_C",
    "SHUFFLE_COPY_D",
    "SHUFFLE_COPY_E",
    "TOMATO",
    "DRINK",
    "CURRY",
    "FOOD_000",
    "FOOD_001",
    "FOOD_002",
    "FOOD_003",
    "FOOD_004",
    "FOOD_005",
    "FOOD_006",
    "FOOD_007",
    "FOOD_008",
    "FOOD_009",
    "FOOD_010",
    "FOOD_011",
    "FOOD_012",
    "FOOD_013",
    "FOOD_014",
    "FOOD_015",
    "FOOD_016",
    "FOOD_017",
    "FOOD_018",
    "FOOD_019",
    "FOOD_020",
    "FOOD_021",
    "FOOD_022",
    "FOOD_023",
    "FOOD_024",
    "FOOD_025",
    "FOOD_026",
    "FOOD_027",
    "FOOD_028",
    "FOOD_029",
    "FOOD_040",
    "FOOD_041",
    "FOOD_042",
    "FOOD_043",
    "FOOD_044",
    "FOOD_045",
    "FOOD_046",
    "FOOD_047",
    "FOOD_048",
    "FOOD_049",
    "FOOD_050",
    "FOOD_051",
    "FOOD_052",
    "FOOD_053",
    "FOOD_054",
    "ITEM_109",
    "CRACKER",
    "PANIC_SPIN",
    "SENSOR_BOMB",
    "GORDO",
    "MEGA_CANNON",
    "FIRE_WING",
    "FLARE_RING",
    "MULTI_MISSILE",
    "SUMMON_METEOR",
    "HOMING_BOMB",
    "ROTATE_BEAM",
    "LASER_WIPER",
    "DRIFT",
    "SHAKE",
    "BAKU_BOMB",
    "DRILL_N",
    "MISSILE_N",
    "PIYORI_N",
    "HYDRAPARTS_1",
    "HYDRAPARTS_2",
    "HYDRAPARTS_3",
    "DRAGOONPARTS_1",
    "DRAGOONPARTS_2",
    "DRAGOONPARTS_3",
    "GIGANTESPARTS_1",
    "GIGANTESPARTS_2",
    "GIGANTESPARTS_3",
    "LEOPARTS_1",
    "LEOPARTS_2",
    "LEOPARTS_3",
    "HYDRAPARTS_12",
    "HYDRAPARTS_13",
    "HYDRAPARTS_23",
    "DRAGOONPARTS_12",
    "DRAGOONPARTS_13",
    "DRAGOONPARTS_23",
    "GIGANTESPARTS_12",
    "GIGANTESPARTS_13",
    "GIGANTESPARTS_23",
    "LEOPARTS_12",
    "LEOPARTS_13",
    "LEOPARTS_23",
    "TREASURE_KEY",
});
static_assert(Items.size() == 153);

constexpr std::array<int, Pages::ToolCount> ValueCount{
    static_cast<int>(Abilities.size()), static_cast<int>(Stats.size()),
    static_cast<int>(PowerUps.size()), static_cast<int>(Machines.size())};

constexpr std::array Refusals{""sv, "NOT NOW"sv, "UNKNOWN KIND"sv, "REFUSED"sv, "GAME SAID NO"sv};

std::string_view Refusal(u32 result) {
    return result < Refusals.size() ? Refusals[result] : Refusals.back();
}

template <typename T>
std::string_view NameAt(const T& names, int index) {
    if (index < 0 || static_cast<std::size_t>(index) >= names.size()) {
        return {};
    }
    if constexpr (std::is_same_v<typename T::value_type, Named>) {
        return names[index].name;
    } else {
        return names[index];
    }
}

/// +1 for Down or Right, -1 for Up or Left, as on the GameCube.
int Direction(u64 pressed, u64 more, u64 less) {
    return ((pressed & more) != 0 ? 1 : 0) - ((pressed & less) != 0 ? 1 : 0);
}

int Wrap(int value, int step, int count) {
    return (value + step + count) % count;
}

template <std::size_t N>
std::optional<std::array<u32, N>> ReadWords(const MailboxAccess& memory, u32 offset) {
    std::array<u8, N * sizeof(u32)> bytes;
    if (!memory.read(offset, bytes)) {
        return std::nullopt;
    }
    std::array<u32, N> words;
    std::memcpy(words.data(), bytes.data(), bytes.size());
    return words;
}

template <std::size_t N>
bool WriteWords(const MailboxAccess& memory, u32 offset, const std::array<u32, N>& words) {
    std::array<u8, N * sizeof(u32)> bytes;
    std::memcpy(bytes.data(), words.data(), bytes.size());
    return memory.write(offset, bytes);
}

} // Anonymous namespace

std::string_view AbilityName(int index) {
    return NameAt(Abilities, index);
}

std::string_view StatName(int index) {
    return NameAt(Stats, index);
}

std::string_view PowerUpName(int index) {
    return index < 0 || static_cast<std::size_t>(index) >= PowerUps.size()
               ? std::string_view{}
               : ItemName(static_cast<int>(PowerUps[index]));
}

std::string_view MachineName(int index) {
    return NameAt(Machines, index);
}

std::string_view ItemName(int kind) {
    return NameAt(Items, kind);
}

u64 Repeater::Step(u64 held, Clock::time_point now) {
    const u64 changed = held ^ last;
    last = held;
    if (changed != 0) {
        next = now + RepeatStart;
        return held & changed;
    }
    if (held == 0 || now < next) {
        return 0;
    }
    next = now + RepeatInterval;
    return held;
}

void Pages::NextPage() {
    page = page == 0 ? PlayerTools : page == PlayerTools ? ItemSpawner : 0;
}

std::optional<Request> Pages::Press(u64 pressed) {
    const int across = Direction(pressed, Button::Right, Button::Left);
    const int down = Direction(pressed, Button::Down, Button::Up);
    const bool a = (pressed & Button::A) != 0;
    const bool b = (pressed & Button::B) != 0;

    if (page == ItemSpawner) {
        item = Wrap(item, down, static_cast<int>(Items.size()));
        if (a || b) {
            return Request{Command::SpawnItem, static_cast<u32>(item), 1, b ? 1U : 0U};
        }
        return std::nullopt;
    }
    if (page != PlayerTools) {
        return std::nullopt;
    }

    tool = Wrap(tool, across, ToolCount);
    int& current = value[tool];
    current = Wrap(current, down, ValueCount[tool]);
    switch (tool) {
    case Ability: {
        u32 kind = Abilities[current].kind;
        if (!a) {
            break;
        }
        if (kind == NoKind) {
            return Request{Command::Spit, 0};
        }
        if (kind == AnyAbility) {
            kind = FirstAbility + random(AbilityCount);
        }
        return Request{Command::Give, kind};
    }
    case Stat:
        if (a != b) {
            return Request{Command::ChangeStat, static_cast<u32>(current), a ? 1 : -1};
        }
        break;
    case PowerUp:
        if (a) {
            return Request{Command::Give, PowerUps[current]};
        }
        break;
    case Machine:
        if (a) {
            return Request{Command::SpawnMachine, Machines[current].kind};
        }
        break;
    }
    return std::nullopt;
}

std::optional<Line> Pages::Text() const {
    if (page == ItemSpawner) {
        return Line{std::string{ItemName(item)}, "--"};
    }
    if (page != PlayerTools) {
        return std::nullopt;
    }
    const int current = value[tool];
    switch (tool) {
    case Ability:
        return Line{std::string{AbilityName(current)}, {}};
    case Stat:
        return Line{std::string{StatName(current)}, {}};
    case PowerUp:
        return Line{std::string{PowerUpName(current)}, {}};
    default:
        return Line{std::string{MachineName(current)}, {}};
    }
}

Menu::Menu(MailboxAccess memory_, std::function<bool()> in_room_, std::function<u32(u32)> random_)
    : memory{std::move(memory_)}, in_room{std::move(in_room_)}, pages{std::move(random_)} {}

u64 Menu::Update(u64 held, Clock::time_point now) {
    if (resting) {
        LOG_INFO(Core, "KARiders debug menu: switched on again");
        resting = false;
    }
    const u64 pressed = held & ~last_held;
    last_held = held;
    kept &= held;

    if (!GameListens(now)) {
        // The page and an open request wait for the game to go on.
        if (waiting && (!beating || now - last_beat > RequestLife)) {
            TakeBack();
        }
        std::scoped_lock lock{text_mutex};
        text.reset();
        return held & ~kept;
    }
    CollectAnswer(now);
    WatchTries(now);

    const bool holds_l = (held & Button::AnyL) != 0;
    if ((pressed & Button::Down) != 0 && (held & (Button::AnyL | Button::AnyR | Button::X)) == 0) {
        kept |= Button::Down;
        pages.NextPage();
    }
    if (pages.Page() != 0) {
        kept |= pressed & Button::AnyL;
        if (holds_l) {
            kept |= pressed & (Button::Pad | Button::A | Button::B | Button::X | Button::Y);
        }
    }
    constexpr u64 used =
        Button::Pad | Button::A | Button::B | Button::X | Button::Y | Button::AnyL | Button::AnyR;
    const u64 acting = repeater.Step(held & used, now) & kept;
    if (holds_l && pages.Page() != 0) {
        if (const auto request = pages.Press(acting)) {
            Send(*request, now);
        }
    }

    {
        std::scoped_lock lock{text_mutex};
        auto line = pages.Text();
        if (line && now < message_until) {
            line = Line{message, {}};
        }
        if (line != text) {
            LOG_DEBUG(Core, "KARiders debug menu: shows '{}'", line ? line->left : "");
            text = std::move(line);
        }
    }
    return held & ~kept;
}

u64 Menu::Rest(u64 held) {
    if (!resting) {
        LOG_INFO(Core, "KARiders debug menu: switched off");
        resting = true;
    }
    last_held = held;
    kept &= held;
    if (waiting) {
        TakeBack();
    }
    trying = false;
    pages.Close();
    message_until = {};
    std::scoped_lock lock{text_mutex};
    text.reset();
    return held & ~kept;
}

std::optional<Line> Menu::Text() const {
    std::scoped_lock lock{text_mutex};
    return text;
}

bool Menu::GameListens(Clock::time_point now) {
    const auto words = ReadWords<3>(memory, Mail::Magic);
    if (!words || (*words)[0] != Mail::MagicValue) {
        beating = false;
        return false;
    }
    if ((*words)[1] != heartbeat) {
        heartbeat = (*words)[1];
        last_beat = now;
        beating = true;
    }
    const u32 status = (*words)[2];
    return beating && now - last_beat < HeartbeatTimeout && (status & Mail::InCity) != 0 &&
           (status & Mail::Online) == 0 && !in_room();
}

void Menu::Send(const Request& request, Clock::time_point now) {
    const auto number = ReadWords<1>(memory, Mail::Request);
    const auto done = ReadWords<1>(memory, Mail::Done);
    if (waiting || !number || !done || *number != *done) {
        return;
    }
    const u32 next = (*number)[0] + 1;
    // The number goes last: the game acts as soon as it sees it.
    if (!WriteWords<3>(
            memory, Mail::Command,
            {static_cast<u32>(request.command), request.kind, static_cast<u32>(request.amount)}) ||
        !WriteWords<3>(memory, Mail::Place, {request.place, 0, 0}) ||
        !WriteWords<1>(memory, Mail::Request, {next})) {
        Say("NO ANSWER", now);
        return;
    }
    waiting = request;
    waiting_number = next;
    trying = false;
    sent_at = heartbeat;
}

void Menu::CollectAnswer(Clock::time_point now) {
    if (!waiting) {
        return;
    }
    const auto words = ReadWords<2>(memory, Mail::Done);
    if (words && (*words)[0] == waiting_number) {
        const u32 result = (*words)[1];
        LOG_INFO(Core, "KARiders debug menu: command {} kind {} amount {} place {}: result {}",
                 static_cast<u32>(waiting->command), waiting->kind, waiting->amount, waiting->place,
                 result);
        if (result != 0) {
            Say(Refusal(result), now);
        } else if (waiting->command == Command::Give || waiting->command == Command::Spit) {
            trying = true;
            tries_over.reset();
        }
        waiting.reset();
    } else if (heartbeat - sent_at > AnswerFrames) {
        LOG_WARNING(Core, "KARiders debug menu: command {} kind {} got no answer",
                    static_cast<u32>(waiting->command), waiting->kind);
        Say("NO ANSWER", now);
        waiting.reset();
    }
}

void Menu::WatchTries(Clock::time_point now) {
    if (!trying) {
        return;
    }
    const auto left = ReadWords<1>(memory, Mail::StillTrying);
    if (left && (*left)[0] != 0) {
        tries_over.reset();
        return;
    }
    // The game's thread writes the result right after the last try: look one frame later.
    if (!tries_over) {
        tries_over = heartbeat;
        return;
    }
    if (*tries_over == heartbeat) {
        return;
    }
    trying = false;
    const auto words = ReadWords<2>(memory, Mail::Done);
    if (words && (*words)[0] == waiting_number && (*words)[1] != 0) {
        LOG_INFO(Core, "KARiders debug menu: did not come: result {}", (*words)[1]);
        Say(Refusal((*words)[1]), now);
    }
}

void Menu::TakeBack() {
    if (const auto done = ReadWords<1>(memory, Mail::Done)) {
        WriteWords<1>(memory, Mail::Request, *done);
    }
    waiting.reset();
}

void Menu::Say(std::string_view text_, Clock::time_point now) {
    message = text_;
    message_until = now + MessageTime;
}

} // namespace Core::KaridersDebugMenu
