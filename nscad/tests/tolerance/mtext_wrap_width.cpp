// NSCAD 2D CAD Kernel - how many characters fit a wrap width. A
// width short of n characters by at most 1e-6 (the same-point distance)
// holds n; before, the slack was 1e-9 of a character.
#include "test_framework.h"
#include "kernel.h"
#include <cstddef>
#include <string>
#include <vector>

using namespace nscad::kernel;

// Character width 1 mm: 6 mm less 0.5 um holds 6, 6 mm less 2 um holds 5.
TEST_CASE(MTextWrap_WidthShortByLessThanDistFitsWord) {
    const double height = 0.001 / policy::TEXT_WIDTH_FACTOR;
    const std::string word = "abcdef";
    const std::vector<std::string> fit = MText::wrap(word, 0.006 - 5e-7, height);
    ASSERT_EQ(fit.size(), std::size_t{1});
    ASSERT_EQ(fit[0], word);
    const std::vector<std::string> split = MText::wrap(word, 0.006 - 2e-6, height);
    ASSERT_EQ(split.size(), std::size_t{2});
    ASSERT_EQ(split[0], std::string("abcde"));
    return true;
}
