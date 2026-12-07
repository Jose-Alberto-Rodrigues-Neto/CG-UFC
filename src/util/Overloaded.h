#pragma once

namespace cg {

/// Builds an overload set from lambdas, for use with std::visit.
template <typename... Fs>
struct Overloaded : Fs... {
    using Fs::operator()...;
};

} // namespace cg
