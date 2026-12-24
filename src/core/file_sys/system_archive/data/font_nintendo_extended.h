// SPDX-License-Identifier: GPL-2.0-or-later

#pragma once

#include <array>

namespace FileSys::SystemArchive::SharedFontData {

// The direction-button, control-pad and stick signs are from Kenney's "Input Prompts" (CC0-1.0,
// https://kenney.nl/assets/input-prompts), added by tools/nx2/font_add_controller_signs.py.
extern const std::array<unsigned char, 16108> FONT_NINTENDO_EXTENDED;

} // namespace FileSys::SystemArchive::SharedFontData
