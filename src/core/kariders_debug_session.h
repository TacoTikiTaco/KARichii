// SPDX-FileCopyrightText: Copyright 2026 KARichii
// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include <optional>
#include <span>
#include <string_view>

#include "common/common_types.h"
#include "core/kariders_debug_menu.h"

namespace Core {
class System;
}

/// Ties the debug menu to the running game: puts the game side into `main`, and hands the menu the
/// controller and the mailbox. One session at a time.
namespace Core::KaridersDebugMenu {

/// Bytes the game side wants behind an image of `main` of this size; 0 for every version but 1.3.3.
u32 RoomBehindMain(u64 image_size, std::string_view build_id);

/// Puts the game side into the image of `main` (its first byte is offset 0). Only version 1.3.3,
/// and only while the two places it writes to hold what they should; returns the mailbox's offset.
std::optional<u64> PatchMain(std::span<u8> image, std::string_view build_id);

/// Starts the menu on a mailbox at this address of the running game.
void Start(System& system, u64 mailbox_address);
/// Ends it; nothing reads the game's memory once this returns.
void Stop();

/// Takes player 1's buttons and returns those the game may see. Free while no menu runs.
u64 FilterButtons(u64 held);
/// What the text box shows now, if it is open.
std::optional<Line> CurrentText();

} // namespace Core::KaridersDebugMenu
