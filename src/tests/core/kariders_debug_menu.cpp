// SPDX-FileCopyrightText: Copyright 2026 KARichii
// SPDX-License-Identifier: GPL-3.0-or-later

#include <array>
#include <chrono>
#include <cstring>
#include <set>
#include <string>
#include <vector>

#include <catch2/catch_test_macros.hpp>

#include "core/kariders_debug_menu.h"

namespace {

using namespace std::chrono_literals;
using namespace Core::KaridersDebugMenu;

/// The game's side: a mailbox that beats once per frame and answers one frame later.
struct Game {
    std::array<u32, 28> words{};
    std::vector<std::array<u32, 4>> asked; ///< command, kind, amount, place
    u32 result = 0;
    bool answers = true;
    bool stands_still = false;
    bool in_room = false;
    Clock::time_point now = Clock::time_point{} + 1h;
    Menu menu{MailboxAccess{[this](u32 offset, std::span<u8> out) {
                                std::memcpy(out.data(), words.data() + offset / 4, out.size());
                                return true;
                            },
                            [this](u32 offset, std::span<const u8> in) {
                                std::memcpy(words.data() + offset / 4, in.data(), in.size());
                                return true;
                            }},
              [this] { return in_room; }, [](u32 count) { return count - 1; }};

    Game() {
        words[0] = Mail::MagicValue;
        words[2] = Mail::InCity | Mail::OnMachine;
    }

    /// One frame with these buttons held; returns what the game sees of them.
    u64 Frame(u64 held) {
        now += 16667us;
        if (stands_still) {
            return menu.Update(held, now);
        }
        ++words[1];
        if (answers && words[3] != words[7]) {
            asked.push_back({words[4], words[5], words[6], words[9]});
            words[8] = result;
            words[7] = words[3];
        }
        return menu.Update(held, now);
    }
    void Tap(u64 button, u64 with = 0) {
        Frame(with);
        Frame(with | button);
        Frame(with);
        Frame(with);
    }
    std::string Left() const {
        const auto line = menu.Text();
        return line ? line->left : "(nothing)";
    }
};

} // Anonymous namespace

TEST_CASE("KARiders debug menu: D-pad Down turns the pages", "[core]") {
    Game game;
    REQUIRE(game.Left() == "(nothing)");
    game.Tap(Button::Down);
    REQUIRE(game.Left() == "NONE");
    game.Tap(Button::Down);
    REQUIRE(game.Left() == "BOX_BLUE");
    REQUIRE(game.menu.Text()->right == "--");
    game.Tap(Button::Down);
    REQUIRE(game.Left() == "(nothing)");
    // With L, R or X held it is no page turn.
    for (const u64 with : {Button::L, Button::ZL, Button::R, Button::ZR, Button::X}) {
        game.Tap(Button::Down, with);
        REQUIRE(game.Left() == "(nothing)");
        game.Frame(0);
    }
}

TEST_CASE("KARiders debug menu: the player tools ask for the right thing", "[core]") {
    Game game;
    game.Tap(Button::Down);
    game.Tap(Button::A, Button::L); // NONE spits a star
    REQUIRE(game.asked.back() == std::array<u32, 4>{9, 0, 1, 0});
    game.Tap(Button::Down, Button::L);
    REQUIRE(game.Left() == "FIRE");
    game.Tap(Button::A, Button::L);
    REQUIRE(game.asked.back() == std::array<u32, 4>{2, 40, 1, 0});
    game.Tap(Button::Up, Button::L);
    game.Tap(Button::Up, Button::L);
    REQUIRE(game.Left() == "SHUFFLE");
    game.Tap(Button::A, Button::L);
    REQUIRE(game.asked.back() == std::array<u32, 4>{2, 55, 1, 0});

    game.Tap(Button::Right, Button::ZL);
    REQUIRE(game.Left() == "WEIGHT");
    game.Tap(Button::Up, Button::L);
    REQUIRE(game.Left() == "ALL");
    game.Tap(Button::A, Button::L);
    REQUIRE(game.asked.back() == std::array<u32, 4>{3, 9, 1, 0});
    game.Tap(Button::B, Button::L);
    REQUIRE(game.asked.back() == std::array<u32, 4>{3, 9, 0xFFFFFFFF, 0});

    game.Tap(Button::Right, Button::L);
    REQUIRE(game.Left() == "CRACKER");
    game.Tap(Button::A, Button::L);
    REQUIRE(game.asked.back() == std::array<u32, 4>{2, 110, 1, 0});

    game.Tap(Button::Right, Button::L);
    game.Tap(Button::Down, Button::L);
    REQUIRE(game.Left() == "LIGHT");
    game.Tap(Button::A, Button::L);
    REQUIRE(game.asked.back() == std::array<u32, 4>{5, 1, 1, 0});
    // All the way round: every machine once, neither of the two the game cannot stand.
    std::set<u32> machines;
    for (const auto first = game.Left(); machines.empty() || game.Left() != first;) {
        game.Tap(Button::A, Button::L);
        machines.insert(game.asked.back()[1]);
        game.Tap(Button::Down, Button::L);
    }
    REQUIRE(machines.size() == 29);
    for (const u32 kind : {28U, 29U}) {
        REQUIRE_FALSE(machines.contains(kind));
    }
    game.Tap(Button::Right, Button::L);
    REQUIRE(game.Left() == "SHUFFLE"); // each tool keeps its value
}

TEST_CASE("KARiders debug menu: the item page spawns ahead with B", "[core]") {
    Game game;
    game.Tap(Button::Down);
    game.Tap(Button::Down);
    game.Tap(Button::Up, Button::L);
    REQUIRE(game.Left() == "TREASURE_KEY");
    game.Tap(Button::B, Button::L);
    REQUIRE(game.asked.back() == std::array<u32, 4>{1, 152, 1, 1});
    game.Tap(Button::A, Button::L);
    REQUIRE(game.asked.back() == std::array<u32, 4>{1, 152, 1, 0});
}

TEST_CASE("KARiders debug menu: the game sees none of the menu's presses", "[core]") {
    Game game;
    REQUIRE(game.Frame(Button::Down) == 0);
    REQUIRE(game.Frame(0) == 0);
    // Without L everything but the page turn reaches the game.
    REQUIRE(game.Frame(Button::A | Button::Up) == (Button::A | Button::Up));
    // A was held before L: the game keeps it, or a charge would end.
    REQUIRE(game.Frame(Button::A | Button::L) == Button::A);
    REQUIRE(game.Frame(Button::A | Button::L | Button::B) == Button::A);
    // B went down with L held and stays hidden after L is let go.
    REQUIRE(game.Frame(Button::B) == 0);
    REQUIRE(game.Frame(0) == 0);
    REQUIRE(game.Frame(Button::B) == Button::B);
    // Other bits, such as the sticks', always pass.
    REQUIRE(game.Frame(Button::L | 1U << 17) == 1U << 17);
}

TEST_CASE("KARiders debug menu: held buttons repeat as on the GameCube", "[core]") {
    Game game;
    game.Tap(Button::Down);
    game.Tap(Button::Right, Button::L);
    game.Tap(Button::Down);
    game.Tap(Button::Down);
    game.Tap(Button::Down); // back on page 1, tool Stat
    REQUIRE(game.Left() == "WEIGHT");
    game.Frame(Button::L);
    for (int frame = 0; frame < 62; ++frame) {
        game.Frame(Button::L | Button::A);
    }
    game.Frame(Button::L);
    game.Frame(Button::L);
    REQUIRE(game.asked.size() == 4); // frames 0, 45, 53 and 61
}

TEST_CASE("KARiders debug menu: closed online, in a room and outside the City", "[core]") {
    Game game;
    game.Tap(Button::Down);
    REQUIRE(game.Left() == "NONE");
    SECTION("online") {
        game.words[2] |= Mail::Online;
    }
    SECTION("room") {
        game.in_room = true;
    }
    SECTION("another mode") {
        game.words[2] = 0;
    }
    SECTION("no patch") {
        game.words[0] = 0;
    }
    REQUIRE(game.Frame(Button::Down) == Button::Down);
    REQUIRE(game.Left() == "(nothing)");
    game.Tap(Button::A, Button::L);
    REQUIRE(game.asked.empty());
}

TEST_CASE("KARiders debug menu: says when the game does not do it", "[core]") {
    Game game;
    game.Tap(Button::Down);
    game.Tap(Button::Down, Button::L);
    SECTION("refused") {
        game.result = 1;
        game.Tap(Button::A, Button::L);
        REQUIRE(game.Left() == "NOT NOW");
    }
    SECTION("no answer") {
        game.answers = false;
        game.Tap(Button::A, Button::L);
        for (int frame = 0; frame < 70; ++frame) {
            game.Frame(0);
        }
        REQUIRE(game.Left() == "NO ANSWER");
        // Nothing more is asked while the old request is open.
        game.Tap(Button::A, Button::L);
        REQUIRE(game.words[3] == 1);
    }
    for (int frame = 0; frame < 100; ++frame) {
        game.Frame(0);
    }
    REQUIRE(game.Left() == "FIRE");
}

TEST_CASE("KARiders debug menu: says when an ability never comes", "[core]") {
    Game game;
    game.Tap(Button::Down);
    game.Tap(Button::Down, Button::L);
    game.words[25] = 240;
    game.Tap(Button::A, Button::L);
    const auto frames = [&game](int count) {
        for (int frame = 0; frame < count; ++frame) {
            game.Frame(0);
        }
    };
    frames(200);
    REQUIRE(game.Left() == "FIRE");
    SECTION("it came") {
        game.words[25] = 0;
        frames(5);
        REQUIRE(game.Left() == "FIRE");
    }
    SECTION("it did not") {
        game.words[25] = 0;
        game.words[8] = 4;
        frames(5);
        REQUIRE(game.Left() == "GAME SAID NO");
        frames(100);
        REQUIRE(game.Left() == "FIRE");
    }
    SECTION("the result is written a moment later") {
        game.words[25] = 0;
        frames(1);
        game.words[8] = 4;
        frames(3);
        REQUIRE(game.Left() == "GAME SAID NO");
    }
    SECTION("something else was asked for since") {
        game.Tap(Button::Down, Button::L);
        game.result = 0;
        game.Tap(Button::A, Button::L);
        REQUIRE(game.asked.size() == 2);
        game.words[25] = 0;
        frames(5);
        REQUIRE(game.Left() == "WHEEL");
    }
}

TEST_CASE("KARiders debug menu: waits while the game stands still", "[core]") {
    Game game;
    game.Tap(Button::Down);
    game.Tap(Button::Down, Button::L);
    game.Frame(Button::L);
    game.Frame(Button::L | Button::A);
    game.stands_still = true;
    game.result = 1;
    const auto wait = [&game](int seconds) {
        for (int frame = 0; frame < seconds * 60; ++frame) {
            game.Frame(0);
        }
    };
    SECTION("fifteen seconds: the answer still counts") {
        wait(15);
        REQUIRE(game.Left() == "(nothing)");
        REQUIRE(game.Frame(Button::Down) == Button::Down);
        game.Frame(0);
        game.stands_still = false;
        game.Frame(0);
        REQUIRE(game.asked.size() == 1);
        REQUIRE(game.Left() == "NOT NOW");
        wait(2);
        REQUIRE(game.Left() == "FIRE");
    }
    SECTION("the match is over: the next one does not get the request") {
        wait(31);
        game.stands_still = false;
        wait(1);
        REQUIRE(game.asked.empty());
        REQUIRE(game.Left() == "FIRE");
        game.Tap(Button::A, Button::L);
        REQUIRE(game.asked.size() == 1);
    }
}

TEST_CASE("KARiders debug menu: switched off in a match and on again", "[core]") {
    Game game;
    game.answers = false;
    game.Tap(Button::Down);
    game.Tap(Button::Down, Button::L);
    game.Frame(Button::L);
    game.Frame(Button::L | Button::A);
    REQUIRE(game.words[3] != game.words[7]);
    // Off: the box and the open request are gone, and the held buttons stay out of the game.
    REQUIRE(game.menu.Rest(Button::L | Button::A) == 0);
    REQUIRE(game.Left() == "(nothing)");
    REQUIRE(game.words[3] == game.words[7]);
    REQUIRE(game.menu.Rest(0) == 0);
    for (const u64 button : {Button::Down, Button::L, Button::L | Button::A}) {
        REQUIRE(game.menu.Rest(button) == button);
        REQUIRE(game.Left() == "(nothing)");
    }
    game.menu.Rest(0);
    // On: closed at first, then as before, with the old choice.
    game.answers = true;
    game.Frame(0);
    REQUIRE(game.Left() == "(nothing)");
    REQUIRE(game.asked.empty());
    game.Tap(Button::Down);
    REQUIRE(game.Left() == "FIRE");
}

TEST_CASE("KARiders debug menu: every item has its own name", "[core]") {
    std::set<std::string_view> names;
    for (int kind = 0; kind <= 152; ++kind) {
        REQUIRE_FALSE(ItemName(kind).empty());
        names.insert(ItemName(kind));
    }
    REQUIRE(names.size() == 153);
    REQUIRE(ItemName(153).empty());
    REQUIRE(ItemName(-1).empty());
    REQUIRE(ItemName(7) == "SPEED_UP");
    REQUIRE(ItemName(39) == "BOMB_COPY");
    REQUIRE(ItemName(110) == "CRACKER");
    REQUIRE(ItemName(128) == "HYDRAPARTS_1");
}
