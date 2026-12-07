#pragma once

#include <cstdint>
#include <filesystem>
#include <span>
#include <vector>

/// Reading and writing of Netpbm color images (PPM), the only image format of the project.
namespace cg::ppm {

/// Decoded PPM raster: `width * height * 3` samples, rows top to bottom, each sample in
/// `[0, maxValue]`.
struct Raster {
    int width = 0;
    int height = 0;
    int maxValue = 0;
    std::vector<std::uint8_t> samples;
};

/// Largest sample value supported (one byte per channel).
inline constexpr int kMaxSupportedValue = 255;

/// Reads a P6 (binary) or P3 (ASCII) file with maxval <= 255; header comments are allowed.
/// Throws std::runtime_error on malformed or unsupported files.
[[nodiscard]] Raster read(const std::filesystem::path& path);

/// Writes an 8-bit binary P6 file from `width * height * 3` RGB bytes (rows top to bottom).
void write(const std::filesystem::path& path, int width, int height,
           std::span<const std::uint8_t> rgb);

} // namespace cg::ppm
