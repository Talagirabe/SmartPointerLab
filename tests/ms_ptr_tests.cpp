#include "MemorySpan.h"
#include "check.hpp"

#include <limits>

void testMsPtr() {
    int values[] = {10, 20, 30};
    MsPtr<int> cursor(values, values, values + 3);
    const auto first = cursor;
    check(*cursor++ == 10 && *cursor == 20, "postincrement");
    check(*++cursor == 30 && *(cursor - 2) == 10, "advance and subtract");
    check(*cursor-- == 30 && *(--cursor) == 10, "decrement");
    check(cursor == first && cursor != cursor + 1, "cursor comparison");
    auto end = cursor + 3;
    checkThrows<std::out_of_range>([&] { (void)*end; }, "dereference end");
    checkThrows<std::out_of_range>([&] { ++end; }, "increment end");
    checkThrows<std::out_of_range>([&] { --cursor; }, "decrement begin");
    checkThrows<std::out_of_range>([&] { (void)(cursor + std::numeric_limits<int>::max()); },
                                   "large offset");
    checkThrows<std::out_of_range>([&] { (void)(cursor - 1); }, "offset before begin");
}
