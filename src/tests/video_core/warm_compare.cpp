// SPDX-FileCopyrightText: Copyright 2026 Eden Emulator Project
// SPDX-License-Identifier: GPL-3.0-or-later

// Whether a program prepared from the game files comes out as the one the game's dispatch builds.
// Hidden, as it needs a player's own files: EDEN_WARM_COMPARE names a file of compute entries in
// pairs, the precache file's and the recorded one of the same key. Needs no GPU.

#include <algorithm>
#include <atomic>
#include <cstdlib>
#include <fstream>
#include <map>
#include <mutex>
#include <sstream>
#include <string>
#include <thread>
#include <vector>

#include <catch2/catch_test_macros.hpp>
#include <fmt/format.h>

#include "shader_recompiler/backend/spirv/emit_spirv.h"
#include "shader_recompiler/exception.h"
#include "shader_recompiler/frontend/maxwell/control_flow.h"
#include "shader_recompiler/frontend/maxwell/translate_program.h"
#include "shader_recompiler/host_translate_info.h"
#include "shader_recompiler/profile.h"
#include "video_core/renderer_vulkan/vk_pipeline_cache.h"
#include "video_core/shader_environment.h"

namespace {

struct Entry {
    VideoCommon::FileEnvironment env;
    Vulkan::ComputePipelineCacheKey key;
};

Entry ReadEntry(std::istream& in, std::streampos end) {
    u32 num_envs{};
    in.read(reinterpret_cast<char*>(&num_envs), sizeof(num_envs));
    if (num_envs != 1) {
        throw std::ios_base::failure("not a compute entry");
    }
    Entry entry;
    entry.env.Deserialize(in, end);
    in.read(reinterpret_cast<char*>(&entry.key), sizeof(entry.key));
    return entry;
}

/// Like PipelineCache's on an NVIDIA card, as far as compute programs ask
Shader::Profile HostProfile() {
    Shader::Profile profile{};
    profile.supported_spirv = 0x00010600;
    profile.unified_descriptor_binding = true;
    profile.support_descriptor_aliasing = true;
    profile.support_int8 = true;
    profile.support_uniform_and_storage_buffer_8bit = true;
    profile.support_storage_buffer_8bit = true;
    profile.support_int16 = true;
    profile.support_uniform_and_storage_buffer_16bit = true;
    profile.support_storage_buffer_16bit = true;
    profile.support_int64 = true;
    profile.support_explicit_workgroup_layout = true;
    profile.support_workgroup_layout_8bit_access = true;
    profile.support_workgroup_layout_16bit_access = true;
    profile.support_vote = true;
    profile.support_quad_shuffles = true;
    profile.support_typeless_image_loads = true;
    profile.support_int64_atomics = true;
    profile.support_shared_int64_atomics = true;
    profile.support_derivative_control = true;
    profile.support_sampled_image_array_nonuniform_indexing = true;
    profile.support_storage_image_array_nonuniform_indexing = true;
    profile.supported_subgroup_stages = ~0U;
    profile.max_compute_shared_memory_size = 49152;
    profile.max_subgroup_size = 32;
    profile.min_ssbo_alignment = 16;
    return profile;
}

Shader::HostTranslateInfo HostInfo() {
    Shader::HostTranslateInfo info{};
    info.min_ssbo_alignment = 16;
    info.max_compute_shared_memory_size = 49152;
    info.support_float64 = true;
    info.support_float16 = true;
    info.support_int64 = true;
    info.support_snorm_render_buffer = true;
    info.support_conditional_barrier = true;
    info.support_byte_addressed_r16 = true;
    info.support_handle_table_arrays = true;
    info.support_storage_image_extended_formats = true;
    info.ApplyDescriptorLimitPolicy();
    return info;
}

/// The SPIR-V, or why there is none
std::vector<u32> Translate(VideoCommon::FileEnvironment& env, std::string& error) {
    static const Shader::Profile profile = HostProfile();
    static const Shader::HostTranslateInfo host_info = HostInfo();
    try {
        VideoCommon::ShaderPools pools;
        Shader::Maxwell::Flow::CFG cfg{env, pools.flow_block, env.StartAddress()};
        auto program =
            Shader::Maxwell::TranslateProgram(pools.inst, pools.block, env, cfg, host_info);
        return Shader::Backend::SPIRV::EmitSPIRV(profile, program);
    } catch (const std::exception& e) {
        error = e.what();
        return {};
    }
}

} // Anonymous namespace

TEST_CASE("Prepared compute programs equal the recorded ones", "[.][warm_compare]") {
    const char* const path = std::getenv("EDEN_WARM_COMPARE");
    REQUIRE(path != nullptr);
    std::ifstream file(path, std::ios::binary | std::ios::ate);
    file.exceptions(std::ifstream::failbit);
    const auto end = file.tellg();
    file.seekg(0);
    std::vector<std::pair<Entry, Entry>> pairs;
    while (file.tellg() != end) {
        auto prepared = ReadEntry(file, end);
        auto recorded = ReadEntry(file, end);
        REQUIRE(prepared.key == recorded.key);
        pairs.emplace_back(std::move(prepared), std::move(recorded));
    }

    static const VideoCommon::GuessMissing guess{};
    std::atomic<size_t> next{};
    std::mutex mutex;
    std::map<std::string, size_t> outcomes;
    std::vector<std::string> lines;
    std::vector<std::jthread> threads;
    const size_t num_threads = std::max(1U, std::thread::hardware_concurrency() / 2);
    for (size_t t = 0; t < num_threads; ++t) {
        threads.emplace_back([&] {
            for (size_t i = next++; i < pairs.size(); i = next++) {
                auto& [prepared, recorded] = pairs[i];
                std::string prepared_error;
                std::string recorded_error;
                prepared.env.SetGuessMissing(&guess);
                const auto a = Translate(prepared.env, prepared_error);
                const auto b = Translate(recorded.env, recorded_error);
                const std::string outcome = !recorded_error.empty() ? "recorded one fails"
                                            : !prepared_error.empty() ? "prepared one fails"
                                            : a == b                  ? "same"
                                                                      : "differs";
                std::scoped_lock lock{mutex};
                ++outcomes[outcome];
                lines.push_back(fmt::format("{:016x} {} {} {} {}{}", recorded.key.unique_hash,
                                            outcome, a.size(), b.size(), prepared_error,
                                            recorded_error));
            }
        });
    }
    threads.clear();
    if (const char* const out = std::getenv("EDEN_WARM_COMPARE_OUT")) {
        std::ranges::sort(lines);
        std::ofstream list(out);
        for (const auto& line : lines) {
            list << line << '\n';
        }
    }
    for (const auto& [outcome, count] : outcomes) {
        fmt::print("{}: {} of {}\n", outcome, count, pairs.size());
    }
    CHECK(outcomes["same"] == pairs.size());
}
