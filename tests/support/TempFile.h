#pragma once

#include <filesystem>
#include <fstream>
#include <string_view>
#include <system_error>

namespace cg::test {

/// A file in the system's temporary directory, written on construction and removed when the
/// object goes out of scope. Files are written in binary mode, so the bytes are kept as given.
class TempFile {
public:
    TempFile(std::string_view name, std::string_view contents)
        : path_(std::filesystem::temp_directory_path() / name) {
        std::ofstream out(path_, std::ios::binary);
        out.write(contents.data(), static_cast<std::streamsize>(contents.size()));
    }

    ~TempFile() {
        std::error_code ignored;
        std::filesystem::remove(path_, ignored);
    }

    TempFile(const TempFile&) = delete;
    TempFile& operator=(const TempFile&) = delete;

    [[nodiscard]] const std::filesystem::path& path() const { return path_; }

private:
    std::filesystem::path path_;
};

} // namespace cg::test
