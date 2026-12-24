// SPDX-FileCopyrightText: Copyright 2026 Lichii Emulator Project
// SPDX-License-Identifier: GPL-3.0-or-later

#include <string>
#include <vector>
#include <catch2/catch_test_macros.hpp>
#include <catch2/generators/catch_generators.hpp>
#include "common/fs/file.h"
#include "common/fs/fs_util.h"
#include "input_common/drivers/virtual_amiibo.h"
#include "tests/common/temp_dir.h"

TEST_CASE("Virtual amiibo distinguishes raw images from NFC text regardless of extension",
          "[input_common]") {
    using Common::Input::NfcState;
    using InputCommon::VirtualAmiibo;
    const Tests::TempDir dir{"lichii-amiibo"};
    VirtualAmiibo reader{"virtual_amiibo"};
    const PadIdentifier pad{};
    reader.PreSetController(pad);
    reader.SetPollingMode(pad, Common::Input::PollingMode::NFC);
    REQUIRE(reader.StartNfcPolling(pad) == NfcState::Success);

    const auto name = GENERATE("tag.bin", "tag.nfc", "tag.NFC");
    CAPTURE(name);
    const auto path = dir / name;
    const auto load = [&](const std::string& bytes) {
        REQUIRE(Common::FS::WriteStringToFile(path, Common::FS::FileType::BinaryFile, bytes) ==
                bytes.size());
        return reader.LoadAmiibo(Common::FS::PathToUTF8String(path));
    };

    SECTION("Raw images are normalized to 540 bytes") {
        const auto size = GENERATE(532, 540, 572);
        CAPTURE(size);
        REQUIRE(load(std::string(size, '\x12')) == VirtualAmiibo::Info::Success);
        std::vector<u8> data;
        REQUIRE(reader.ReadAmiiboData(pad, data) == NfcState::Success);
        std::vector<u8> expected(size, 0x12);
        expected.resize(540);
        CHECK(data == expected);
    }

    SECTION("The game is told the tag's own UID") {
        // 04 A1 B2 C3 D4 E5 F6 with its check bytes, as a dump of the tag and as a decrypted file.
        const std::vector<u8> uid{0x04, 0xA1, 0xB2, 0xC3, 0xD4, 0xE5, 0xF6};
        const std::string tag_start = "\x04\xA1\xB2\x9F\xC3\xD4\xE5\xF6\x04";
        const std::string locks = "\x48\x0F\xE0\xF1\x10\xFF\xEE";
        std::string bytes(540, '\0');
        SECTION("dump") {
            bytes.replace(0, tag_start.size(), tag_start);
            bytes.replace(tag_start.size(), locks.size(), locks);
        }
        SECTION("decrypted file") {
            bytes.replace(0, 1, tag_start, 8, 1);
            bytes.replace(1, locks.size(), locks);
            bytes.replace(0x1D4, 8, tag_start, 0, 8);
        }
        REQUIRE(load(bytes) == VirtualAmiibo::Info::Success);
        const auto status = reader.GetNfc(pad);
        CHECK(status.uuid_length == 7);
        CHECK(std::vector<u8>(status.uuid.begin(), status.uuid.begin() + 7) == uid);
    }

    SECTION("Flipper text is not a raw image even at an accepted file size") {
        const auto size = GENERATE(532, 540, 572, 1024, 4096);
        CAPTURE(size);
        std::string text = "Filetype: Flipper NFC device\nVersion: 4\n";
        text.resize(size, ' ');
        CHECK(load(text) == VirtualAmiibo::Info::NotAnAmiibo);
        CHECK(reader.GetCurrentState() == VirtualAmiibo::State::WaitingForAmiibo);
        CHECK(reader.GetLastFilePath().empty());
    }
}
