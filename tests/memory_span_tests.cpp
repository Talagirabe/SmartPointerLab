#include "MemorySpan.h"
#include "check.hpp"

void testMemorySpan() {
    checkThrows<std::invalid_argument>([] { MemorySpan<int> span(-1); }, "negative size");
    MemorySpan<int> span(3);
    check(span.get_size() == 3 && span.get_capacity() == 3, "MemorySpan size");
    checkThrows<std::out_of_range>([&] { span.set(-1, 0); }, "negative index");
    checkThrows<std::out_of_range>([&] { span.get(3); }, "index at end");
    span.set(0, 42);

    auto unique = span.get(0);
    auto shared = span.copy(0);
    auto cursor = span.locate(0);
    *unique = 1;
    *shared = 2;
    check(*cursor == 42, "copies are independent");
    MemorySpan<int> destination = std::move(span);
    check(span.get_size() == 0 && destination.get_size() == 3, "MemorySpan move");
    *cursor = 17;
    check(*destination.locate(0) == 17, "locate refers to original element");

    destination = MemorySpan<int>{};
    check(*cursor == 17, "cursor keeps old backing array alive");
}
