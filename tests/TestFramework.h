// TestFramework.h
// A tiny test helper so the tests need no external library.
// Each CHECK prints a line; the program returns 1 if any check failed,
// which CTest reports as a failed test.

#ifndef CARDCLASH_TESTFRAMEWORK_H
#define CARDCLASH_TESTFRAMEWORK_H

#include <iostream>
#include <string>

namespace test {

inline int& failures() { static int count = 0; return count; }
inline int& passes()   { static int count = 0; return count; }

inline void check(bool condition, const std::string& text, const char* file, int line)
{
    if (condition) {
        passes()++;
    } else {
        failures()++;
        std::cout << "  FAIL: " << text << "  (" << file << ":" << line << ")\n";
    }
}

inline void section(const std::string& name)
{
    std::cout << "[test] " << name << "\n";
}

inline int finish(const std::string& suite)
{
    std::cout << suite << ": " << passes() << " checks passed, "
              << failures() << " failed\n";
    return failures() == 0 ? 0 : 1;
}

}

#define CHECK(condition) test::check((condition), #condition, __FILE__, __LINE__)

#endif
