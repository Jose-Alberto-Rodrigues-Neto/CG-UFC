#include "image/Ppm.h"

#include <cctype>
#include <fstream>
#include <stdexcept>
#include <string>

namespace cg::ppm {
namespace {

constexpr char kCommentMarker = '#';
constexpr int kChannels = 3;

std::runtime_error error(const std::filesystem::path& path, const std::string& what) {
    return std::runtime_error("PPM " + path.string() + ": " + what);
}

/// Next header integer, skipping whitespace and `#` comment lines.
int readHeaderInt(std::istream& in, const std::filesystem::path& path) {
    for (int c = in.peek(); c != EOF; c = in.peek()) {
        if (std::isspace(c)) {
            in.get();
        } else if (c == kCommentMarker) {
            std::string comment;
            std::getline(in, comment);
        } else {
            break;
        }
    }
    int value = 0;
    if (!(in >> value)) {
        throw error(path, "invalid header");
    }
    return value;
}

} // namespace

Raster read(const std::filesystem::path& path) {
    std::ifstream in(path, std::ios::binary);
    if (!in) {
        throw error(path, "cannot open file");
    }
    std::string magic;
    in >> magic;
    const bool binary = magic == "P6";
    if (!binary && magic != "P3") {
        throw error(path, "expected a P6 or P3 file");
    }
    Raster raster;
    raster.width = readHeaderInt(in, path);
    raster.height = readHeaderInt(in, path);
    raster.maxValue = readHeaderInt(in, path);
    if (raster.width <= 0 || raster.height <= 0 || raster.maxValue <= 0 ||
        raster.maxValue > kMaxSupportedValue) {
        throw error(path, "unsupported size or maxval");
    }
    raster.samples.resize(static_cast<std::size_t>(raster.width) *
                          static_cast<std::size_t>(raster.height) * kChannels);
    if (binary) {
        in.get(); // exactly one whitespace character separates maxval from the data
        if (!in.read(reinterpret_cast<char*>(raster.samples.data()),
                     static_cast<std::streamsize>(raster.samples.size()))) {
            throw error(path, "truncated pixel data");
        }
    } else {
        for (auto& sample : raster.samples) {
            int value = 0;
            if (!(in >> value)) {
                throw error(path, "truncated pixel data");
            }
            if (value < 0 || value > raster.maxValue) {
                throw error(path, "sample outside [0, maxval]");
            }
            sample = static_cast<std::uint8_t>(value);
        }
    }
    return raster;
}

void write(const std::filesystem::path& path, int width, int height,
           std::span<const std::uint8_t> rgb) {
    std::ofstream out(path, std::ios::binary);
    if (!out) {
        throw error(path, "cannot open for writing");
    }
    out << "P6\n" << width << " " << height << "\n" << kMaxSupportedValue << "\n";
    out.write(reinterpret_cast<const char*>(rgb.data()), static_cast<std::streamsize>(rgb.size()));
}

} // namespace cg::ppm
