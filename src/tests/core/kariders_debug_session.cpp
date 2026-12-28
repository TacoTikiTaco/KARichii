// SPDX-FileCopyrightText: Copyright 2026 KARichii
// SPDX-License-Identifier: GPL-3.0-or-later

#include <algorithm>
#include <cstring>
#include <vector>

#include <catch2/catch_test_macros.hpp>

#include "core/kariders_debug_session.h"

namespace {

using namespace Core::KaridersDebugMenu;

#include "core/kariders_debug_patch.inc"

/// An empty `main` of version 1.3.3 that holds the one call the game side replaces.
std::vector<u8> Main(u64 room) {
    std::vector<u8> image(CodeOffset + room);
    std::memcpy(image.data() + HookOffset, &HookOld, sizeof(HookOld));
    return image;
}

u32 WordAt(const std::vector<u8>& image, u64 offset) {
    u32 word;
    std::memcpy(&word, image.data() + offset, sizeof(word));
    return word;
}

} // Anonymous namespace

TEST_CASE("KaridersDebugSession: Room is added behind main of version 1.3.3 only", "[core]") {
    REQUIRE(RoomBehindMain(CodeOffset, PatchBuildId) == CodeRoom);
    REQUIRE(RoomBehindMain(CodeOffset - 0x1000, PatchBuildId) == 0);
    REQUIRE(RoomBehindMain(CodeOffset + 0x1000, PatchBuildId) == 0);
    REQUIRE(RoomBehindMain(CodeOffset, "00112233445566778899AABBCCDDEEFF00112233") == 0);
    REQUIRE(CodeRoom % 0x1000 == 0);
    REQUIRE(sizeof(PatchCode) <= CodeRoom);
    REQUIRE(MailboxOffset + MailboxSize <= CodeOffset);
}

TEST_CASE("KaridersDebugSession: The game side goes into the room, one call changes", "[core]") {
    auto image = Main(CodeRoom);
    REQUIRE(PatchMain(image, PatchBuildId) == MailboxOffset);
    REQUIRE(WordAt(image, HookOffset) == HookNew);
    REQUIRE(std::memcmp(image.data() + CodeOffset, PatchCode, sizeof(PatchCode)) == 0);
    // The new call leads to the first byte of the room.
    const s64 words = static_cast<s32>(HookNew << 6) >> 6;
    REQUIRE((HookNew >> 26) == 0x25);
    REQUIRE(static_cast<s64>(HookOffset) + words * 4 == static_cast<s64>(CodeOffset));
    // Nothing else of the game changes.
    std::memcpy(image.data() + HookOffset, &HookOld, sizeof(HookOld));
    image.resize(CodeOffset);
    REQUIRE(std::ranges::equal(image, Main(0)));
}

TEST_CASE("KaridersDebugSession: Nothing changes where something is not as expected", "[core]") {
    SECTION("no room was added") {
        auto image = Main(0);
        REQUIRE_FALSE(PatchMain(image, PatchBuildId));
        REQUIRE(std::ranges::equal(image, Main(0)));
    }
    SECTION("another version") {
        auto image = Main(CodeRoom);
        REQUIRE_FALSE(PatchMain(image, "00112233445566778899AABBCCDDEEFF00112233"));
        REQUIRE(std::ranges::equal(image, Main(CodeRoom)));
    }
    SECTION("the call is not the game's own") {
        auto image = Main(CodeRoom);
        image[HookOffset] ^= 1;
        const auto before = image;
        REQUIRE_FALSE(PatchMain(image, PatchBuildId));
        REQUIRE(std::ranges::equal(image, before));
    }
    SECTION("the mailbox is in use") {
        auto image = Main(CodeRoom);
        image[MailboxOffset + 4] = 1;
        const auto before = image;
        REQUIRE_FALSE(PatchMain(image, PatchBuildId));
        REQUIRE(std::ranges::equal(image, before));
    }
}
