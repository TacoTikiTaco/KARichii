// SPDX-FileCopyrightText: Copyright 2026 Eden Emulator Project
// SPDX-License-Identifier: GPL-3.0-or-later

#include <chrono>
#include <catch2/catch_test_macros.hpp>
#include "core/frontend/applets/error.h"

TEST_CASE("The default error applet reports that the error was seen", "[core][applets]") {
    // Without this answer a game waits for its error window forever, as in the windowless frontend.
    const Core::Frontend::DefaultErrorApplet applet;
    const auto error = Core::Frontend::ErrorCode::FromU64(0x50'00000843);
    int finished = 0;
    applet.ShowError(error, [&] { ++finished; });
    REQUIRE(finished == 1);
    applet.ShowErrorWithTimestamp(error, std::chrono::seconds{1}, [&] { ++finished; });
    REQUIRE(finished == 2);
    applet.ShowCustomErrorText(error, "main", "detail", [&] { ++finished; });
    REQUIRE(finished == 3);
}
