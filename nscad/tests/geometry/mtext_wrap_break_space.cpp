// NSCAD 2D CAD Kernel - MText Wrap Break Space Search
//
// These are REGRESSION TESTS for
//
// What fixes: wrap_paragraph searched for a break space with an
// unbounded std::string::rfind over the whole paragraph prefix. For a long
// word without spaces every line rescanned the whole prefix, so wrapping was
// O(n^2) (about 1 s at 255 KB). The search is now bounded to the current
// line (i, cut), because any space found at or before i was rejected anyway.
//
// is a complexity fix with unchanged output. These tests therefore pin
// the exact output of the original implementation, so that the faster search is
// proven to keep the wrapping behavior identical.
//
// Test geometry:
//     MTextWrap_LongWord: a 12 byte word without spaces is cut into 5 byte
//         lines.
//     MTextWrap_BreakAtSpace: a space inside the current line is used as the
//         break point.
//     MTextWrap_LeadingSpaceNotUsed: a space at the line start is never used
//         as a break point.
//     MTextWrap_SpaceBeforeLineStartIgnored: a space before the current line
//         start is ignored.
//     MTextWrap_Utf8NotSplit: a multi byte character is never split across
//         two lines.
//     MTextWrap_LongWordLarge: a 200000 byte word yields 40000 lines, which
//         is the quadratic case the fix removes.
#include "test_framework.h"
#include "kernel.h"
#include "nscad/mtext.hpp"
#include <string>
#include <vector>
#include <cstddef>

using namespace nscad::kernel;

namespace {

// Width and height used by every test. TEXT_WIDTH_FACTOR is 0.6, so a
// width of 3.0 with a height of 1.0 allows 5 bytes per line.
constexpr double kWidth = 3.0;
constexpr double kHeight = 1.0;
constexpr std::size_t kMaxBytes = 5;

// Number of bytes of the UTF-8 sequence started by the given lead byte.
std::size_t utf8_seq_len(unsigned char lead) {
    if (lead < 0x80) return 1;
    if ((lead & 0xE0) == 0xC0) return 2;
    if ((lead & 0xF0) == 0xE0) return 3;
    if ((lead & 0xF8) == 0xF0) return 4;
    return 1;
}

// True when the string starts with a continuation byte or ends with an
// incomplete UTF-8 sequence, that is when a character was split.
bool has_partial_utf8(const std::string& s) {
    if (s.empty()) return false;
    if ((static_cast<unsigned char>(s.front()) & 0xC0) == 0x80) return true;
    std::size_t lead = s.size() - 1;
    while (lead > 0 && (static_cast<unsigned char>(s[lead]) & 0xC0) == 0x80) {
        --lead;
    }
    return (s.size() - lead) < utf8_seq_len(static_cast<unsigned char>(s[lead]));
}

} // namespace

TEST_CASE(MTextWrap_LongWord) {
    const std::vector<std::string> lines = MText::wrap("abcdefghijkl", kWidth, kHeight);
    const std::vector<std::string> expected = {"abcde", "fghij", "kl"};
    ASSERT_EQ(lines.size(), expected.size());
    ASSERT_EQ(expected[0].size(), kMaxBytes);
    for (std::size_t i = 0; i < expected.size(); ++i) {
        ASSERT_TRUE(lines[i] == expected[i]);
    }
    return true;
}

TEST_CASE(MTextWrap_BreakAtSpace) {
    const std::vector<std::string> lines = MText::wrap("abc defgh ij", kWidth, kHeight);
    // The space at index 3 breaks the first line. The space at index 9 is the
    // start of the last line and is not consumed, so the last line keeps it.
    const std::vector<std::string> expected = {"abc", "defgh", " ij"};
    ASSERT_EQ(lines.size(), expected.size());
    for (std::size_t i = 0; i < expected.size(); ++i) {
        ASSERT_TRUE(lines[i] == expected[i]);
    }
    return true;
}

TEST_CASE(MTextWrap_LeadingSpaceNotUsed) {
    const std::vector<std::string> lines = MText::wrap(" abcdefg", kWidth, kHeight);
    const std::vector<std::string> expected = {" abcd", "efg"};
    ASSERT_EQ(lines.size(), expected.size());
    for (std::size_t i = 0; i < expected.size(); ++i) {
        ASSERT_TRUE(lines[i] == expected[i]);
    }
    return true;
}

TEST_CASE(MTextWrap_SpaceBeforeLineStartIgnored) {
    const std::vector<std::string> lines = MText::wrap("ab cdefghijklm", kWidth, kHeight);
    const std::vector<std::string> expected = {"ab", "cdefg", "hijkl", "m"};
    ASSERT_EQ(lines.size(), expected.size());
    for (std::size_t i = 0; i < expected.size(); ++i) {
        ASSERT_TRUE(lines[i] == expected[i]);
    }
    return true;
}

TEST_CASE(MTextWrap_Utf8NotSplit) {
    // "ab" followed by four copies of the two byte character U+00E7.
    std::string text = "ab";
    for (int i = 0; i < 4; ++i) text += "\xC3\xA7";

    const std::vector<std::string> lines = MText::wrap(text, kWidth, kHeight);
    ASSERT_TRUE(!lines.empty());
    ASSERT_TRUE(lines[0] == "ab\xC3\xA7");
    for (std::size_t i = 0; i < lines.size(); ++i) {
        ASSERT_FALSE(has_partial_utf8(lines[i]));
    }
    return true;
}

TEST_CASE(MTextWrap_LongWordLarge) {
    const std::string text(200000, 'x');
    const std::vector<std::string> lines = MText::wrap(text, kWidth, kHeight);
    ASSERT_EQ(lines.size(), std::size_t{40000});
    for (std::size_t i = 0; i < lines.size(); ++i) {
        ASSERT_TRUE(lines[i] == "xxxxx");
    }
    return true;
}
