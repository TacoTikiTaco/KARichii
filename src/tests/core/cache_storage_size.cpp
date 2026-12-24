// SPDX-FileCopyrightText: Copyright 2026 Lichii Emulator Project
// SPDX-License-Identifier: GPL-3.0-or-later

#include <cstring>
#include <memory>
#include <vector>

#include <catch2/catch_test_macros.hpp>

#include "core/core.h"
#include "core/file_sys/control_metadata.h"
#include "core/file_sys/savedata_factory.h"
#include "core/file_sys/vfs/vfs_vector.h"
#include "core/hle/service/filesystem/save_data_controller.h"
#include "tests/core/system_test_context.h"

TEST_CASE("The cache storage's size is read from an application's metadata", "[file_sys]") {
    // Offsets of the application control property, as in retail titles
    std::vector<u8> bytes(sizeof(FileSys::RawNACP));
    const auto write = [&](size_t offset, u64 value) {
        std::memcpy(bytes.data() + offset, &value, sizeof(value));
    };
    write(0x3170, 0x4000000);
    write(0x3178, 0x100000);
    const FileSys::NACP nacp{std::make_shared<FileSys::VectorVfsFile>(bytes, "control.nacp")};
    CHECK(nacp.GetCacheStorageSize() == 0x4000000);
    CHECK(nacp.GetCacheStorageJournalSize() == 0x100000);
}

TEST_CASE("An application without metadata has room in its cache storage", "[file_sys]") {
    // Kirby Air Riders keeps its recorded matches there and saves none when it is told a size of 0.
    ScopedSystemTestContext environment;
    Core::System system;
    constexpr u64 program_id = 0x0100000000001234;
    const auto factory = std::make_shared<FileSys::SaveDataFactory>(
        system, program_id, std::make_shared<FileSys::VectorVfsDirectory>());
    const Service::FileSystem::SaveDataController controller{system, factory};
    const auto size = controller.GetCacheStorageSize(program_id);
    CHECK(size.normal > 0);
    CHECK(size.journal > 0);
}
