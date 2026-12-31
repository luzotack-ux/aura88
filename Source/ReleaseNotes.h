#pragma once
#include <filesystem>
#include <system_error>
#include <string_view>
#include <string>
namespace aura::release {
inline constexpr char version[] = "0.7.1";
inline constexpr char edition[] = "Gold / Adaptive Intelligence";
// One atomic directory claim per version. No DAW state or DSP is involved.
// A read-only profile is reported separately so the editor can fall back to once per process.
enum class Claim { first, seen, unavailable };
inline Claim claim(const std::filesystem::path& root, std::string_view v = version) {
    // Reject invalid version paths; the plugin only passes its compiled-in version.
    if(v.empty() || v.find_first_not_of("0123456789.") != std::string_view::npos || v=="." || v=="..") return Claim::unavailable;
    std::error_code ec;
    std::filesystem::create_directories(root, ec);
    if(ec) return Claim::unavailable;
    auto marker = root / ("shown-" + std::string(v));
    const bool created = std::filesystem::create_directory(marker, ec);
    if(ec) return Claim::unavailable;
    return created ? Claim::first : Claim::seen;
}
}
