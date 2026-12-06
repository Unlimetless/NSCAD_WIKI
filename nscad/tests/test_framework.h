#ifndef TEST_FRAMEWORK_H
#define TEST_FRAMEWORK_H

#include <iostream>
#include <string>
#include <cmath>
#include <vector>
#include <functional>

// ANSI colors disabled on Windows consoles without VT support
#if defined(_WIN32)
#define T_COLOR_RED ""
#define T_COLOR_GREEN ""
#define T_COLOR_RESET ""
#else
#define T_COLOR_RED "\033[31m"
#define T_COLOR_GREEN "\033[32m"
#define T_COLOR_RESET "\033[0m"
#endif

namespace nscad::test {

struct TestCase {
    std::string name;
    std::function<bool()> test_fn;
};

class TestRunner {
public:
    static TestRunner& instance() {
        static TestRunner runner;
        return runner;
    }

    void register_test(const std::string& name, std::function<bool()> test_fn) {
        tests_.push_back({name, std::move(test_fn)});
    }

    int run_all() {
        int passed = 0;
        int failed = 0;

        std::cout << "\n=======================================================\n";
        std::cout << "  NSCAD Kernel Unit Tests (C++20 Standalone)\n";
        std::cout << "=======================================================\n\n";

        for (const auto& test : tests_) {
            std::cout << "[ RUN      ] " << test.name << "\n";
            const bool result = test.test_fn();
            if (result) {
                std::cout << T_COLOR_GREEN "[       OK ]" T_COLOR_RESET " " << test.name << "\n";
                passed++;
            } else {
                std::cout << T_COLOR_RED "[  FAILED  ]" T_COLOR_RESET " " << test.name << "\n";
                failed++;
            }
        }

        std::cout << "\n-------------------------------------------------------\n";
        std::cout << "Total Tests: " << tests_.size()
                  << " | " T_COLOR_GREEN "Passed: " << passed << T_COLOR_RESET
                  << " | " T_COLOR_RED "Failed: " << failed << T_COLOR_RESET "\n";
        std::cout << "=======================================================\n\n";

        return (failed == 0) ? 0 : 1;
    }

private:
    std::vector<TestCase> tests_;
};

#define TEST_CASE(name) \
    static bool test_func_##name(); \
    namespace { \
        struct TestRegistrar_##name { \
            TestRegistrar_##name() { \
                ::nscad::test::TestRunner::instance().register_test(#name, test_func_##name); \
            } \
        } registrar_##name; \
    } \
    static bool test_func_##name()

#define ASSERT_TRUE(condition) \
    do { \
        if (!(condition)) { \
            std::cerr << "  " T_COLOR_RED "Assertion failed:" T_COLOR_RESET " (" #condition ") at " << __FILE__ << ":" << __LINE__ << "\n"; \
            return false; \
        } \
    } while (0)

#define ASSERT_FALSE(condition) \
    do { \
        if (condition) { \
            std::cerr << "  " T_COLOR_RED "Assertion failed:" T_COLOR_RESET " !(" #condition ") at " << __FILE__ << ":" << __LINE__ << "\n"; \
            return false; \
        } \
    } while (0)

#define ASSERT_EQ(val1, val2) \
    do { \
        if ((val1) != (val2)) { \
            std::cerr << "  " T_COLOR_RED "Assertion failed:" T_COLOR_RESET " " #val1 " == " #val2 \
                      << " (at " << __FILE__ << ":" << __LINE__ << ")\n"; \
            return false; \
        } \
    } while (0)

#define ASSERT_NEAR(val1, val2, eps) \
    do { \
        if (std::abs((val1) - (val2)) > (eps)) { \
            std::cerr << "  " T_COLOR_RED "Assertion failed:" T_COLOR_RESET " |" #val1 " - " #val2 "| <= " #eps \
                      << " (diff: " << std::abs((val1) - (val2)) << " vs " << (eps) << ") at " \
                      << __FILE__ << ":" << __LINE__ << "\n"; \
            return false; \
        } \
    } while (0)

} // namespace nscad::test

#endif // TEST_FRAMEWORK_H
