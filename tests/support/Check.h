#pragma once

#include <cstdio>
#include <cstdlib>
#include <string_view>

/// Minimal test harness shared by the test programs: every check prints one line, failures are
/// counted, and `summary()` gives the program's exit code (registered with CTest).
namespace cg::test {

struct Tally {
    int total = 0;
    int failed = 0;
};

inline Tally& tally() {
    static Tally instance;
    return instance;
}

/// Records one check and prints `[ ok ] name` or `[FAIL] name`. Returns `passed`.
inline bool check(bool passed, std::string_view name) {
    Tally& t = tally();
    ++t.total;
    if (!passed) {
        ++t.failed;
    }
    std::printf("[%s] %.*s\n", passed ? " ok " : "FAIL", static_cast<int>(name.size()),
                name.data());
    return passed;
}

/// Prints `passed/total checks passed` and returns EXIT_SUCCESS only when nothing failed.
inline int summary() {
    const Tally& t = tally();
    std::printf("\n%d/%d checks passed\n", t.total - t.failed, t.total);
    return t.failed == 0 ? EXIT_SUCCESS : EXIT_FAILURE;
}

/// Whether `action` throws an exception of type `Exception` (or derived from it).
template <typename Exception, typename Action>
bool throws(Action&& action) {
    try {
        action();
    } catch (const Exception&) {
        return true;
    } catch (...) {
        return false;
    }
    return false;
}

} // namespace cg::test
