#include "io/TokenReader.h"

#include <cctype>
#include <charconv>
#include <fstream>
#include <sstream>

namespace cg::io {
namespace {

constexpr char kCommentMarker = '#';
constexpr char kPlusSign = '+';

bool isSpace(char c) {
    return std::isspace(static_cast<unsigned char>(c)) != 0;
}

/// Parses the whole token as a number of type T (a leading '+' is accepted).
template <typename T>
std::optional<T> parseWhole(std::string_view token) {
    if (!token.empty() && token.front() == kPlusSign) {
        token.remove_prefix(1);
    }
    T value{};
    const char* end = token.data() + token.size();
    const auto [last, error] = std::from_chars(token.data(), end, value);
    if (error != std::errc{} || last != end) {
        return std::nullopt;
    }
    return value;
}

} // namespace

TokenReader::TokenReader(std::filesystem::path file) : file_(std::move(file)) {
    std::ifstream in(file_, std::ios::binary);
    if (!in) {
        throw ParseError(file_, 0, "cannot open scene file");
    }
    std::ostringstream contents;
    contents << in.rdbuf();
    text_ = contents.str();
}

void TokenReader::skipWhitespaceAndComments() {
    while (position_ < text_.size()) {
        const char c = text_[position_];
        if (c == '\n') {
            ++line_;
            ++position_;
        } else if (isSpace(c)) {
            ++position_;
        } else if (c == kCommentMarker) {
            const std::size_t endOfLine = text_.find('\n', position_);
            position_ = endOfLine == std::string::npos ? text_.size() : endOfLine;
        } else {
            return;
        }
    }
}

std::optional<std::string_view> TokenReader::next() {
    skipWhitespaceAndComments();
    if (position_ >= text_.size()) {
        return std::nullopt;
    }
    const std::size_t start = position_;
    while (position_ < text_.size() && !isSpace(text_[position_])) {
        ++position_;
    }
    tokenLine_ = line_;
    return std::string_view(text_).substr(start, position_ - start);
}

std::string_view TokenReader::word(std::string_view what) {
    const auto token = next();
    if (!token) {
        tokenLine_ = line_;
        fail("unexpected end of file, expected " + std::string(what));
    }
    return *token;
}

float TokenReader::toNumber(std::string_view token, std::string_view what) const {
    const auto value = parseWhole<float>(token);
    if (!value) {
        fail("expected a number for " + std::string(what) + ", found '" + std::string(token) + "'");
    }
    return *value;
}

float TokenReader::number(std::string_view what) {
    return toNumber(word(what), what);
}

int TokenReader::integer(std::string_view what) {
    const std::string_view token = word(what);
    const auto value = parseWhole<int>(token);
    if (!value) {
        fail("expected an integer for " + std::string(what) + ", found '" + std::string(token) +
             "'");
    }
    return *value;
}

Point3f TokenReader::point(std::string_view what) {
    const float x = number(what);
    const float y = number(what);
    const float z = number(what);
    return {x, y, z};
}

Vec3f TokenReader::vector(std::string_view what) {
    const float x = number(what);
    const float y = number(what);
    const float z = number(what);
    return {x, y, z};
}

Color TokenReader::color(std::string_view what) {
    const float r = number(what);
    const float g = number(what);
    const float b = number(what);
    return {r, g, b};
}

void TokenReader::fail(const std::string& message) const {
    throw ParseError(file_, tokenLine_, message);
}

std::filesystem::path TokenReader::resolve(std::string_view path) const {
    std::filesystem::path result(path);
    if (result.is_relative()) {
        result = file_.parent_path() / result;
    }
    return result;
}

} // namespace cg::io
