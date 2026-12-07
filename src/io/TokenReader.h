#pragma once

#include <filesystem>
#include <optional>
#include <stdexcept>
#include <string>
#include <string_view>

#include "image/Color.h"
#include "math/Vec3.h"

namespace cg::io {

/// Error in a scene file, reported as `file:line: message`.
class ParseError : public std::runtime_error {
public:
    ParseError(const std::filesystem::path& file, int line, const std::string& message)
        : std::runtime_error(file.string() + ":" + std::to_string(line) + ": " + message) {}
};

/// Splits a scene file into whitespace-separated tokens and reads typed values from them.
/// A token starting with `#` begins a comment that runs to the end of the line. Every read
/// throws ParseError, with the file and line, when the value is missing or malformed.
class TokenReader {
public:
    /// Reads the whole file. Throws ParseError if it cannot be opened.
    explicit TokenReader(std::filesystem::path file);

    /// Next token, or nullopt at the end of the file.
    [[nodiscard]] std::optional<std::string_view> next();

    /// `what` names the expected value in error messages ("radius", "material name"...).
    [[nodiscard]] std::string_view word(std::string_view what);
    [[nodiscard]] float number(std::string_view what);
    [[nodiscard]] int integer(std::string_view what);
    [[nodiscard]] Point3f point(std::string_view what);
    [[nodiscard]] Vec3f vector(std::string_view what);
    [[nodiscard]] Color color(std::string_view what);

    /// Parses an already-read token as a number (for values that may also be keywords).
    [[nodiscard]] float toNumber(std::string_view token, std::string_view what) const;

    /// Throws ParseError at the line of the last token read.
    [[noreturn]] void fail(const std::string& message) const;

    [[nodiscard]] const std::filesystem::path& file() const { return file_; }
    /// `path` as written in the file, resolved against the directory of this file when relative.
    [[nodiscard]] std::filesystem::path resolve(std::string_view path) const;

private:
    void skipWhitespaceAndComments();

    std::filesystem::path file_;
    std::string text_;
    std::size_t position_ = 0;
    int line_ = 1;
    int tokenLine_ = 1;
};

} // namespace cg::io
