#include "sequence.hpp"
#include "report.hpp"

#include <algorithm>
#include <chrono>
#include <cstdint>

namespace {
using Clock = std::chrono::steady_clock;

struct Item {
    static inline std::size_t live = 0;
    std::uint64_t value;
    explicit Item(std::uint64_t v) : value(v) { ++live; }
    ~Item() { --live; }
};

template<bool smart>
Sample measure(std::size_t count) {
    std::uint64_t sum = 0;
    std::size_t bytes;
    const auto start = Clock::now();
    if constexpr (smart) {
        Sequence<Item> items(count);
        for (std::size_t i = 0; i < count; ++i) items.push(makeSmrt<Item>(i));
        bytes = count * sizeof(SmrtPtr<Item>) + smart_detail::liveBytes;
        for (std::size_t i = 0; i < count; ++i) sum += items.at(i)->value;
        if (smart_detail::liveObjects != count || Item::live != count)
            throw std::runtime_error("unexpected number of live smart objects");
    } else {
        auto** items = new Item*[count];
        std::size_t allocated = 0;
        try {
            for (; allocated < count; ++allocated) items[allocated] = new Item(allocated);
        } catch (...) {
            while (allocated) delete items[--allocated];
            delete[] items;
            throw;
        }
        bytes = count * sizeof(Item*) + Item::live * sizeof(Item);
        for (std::size_t i = 0; i < count; ++i) sum += items[i]->value;
        while (allocated) delete items[--allocated];
        delete[] items;
    }
    const auto elapsed = std::chrono::duration<double, std::micro>(Clock::now() - start);
    const auto n = static_cast<std::uint64_t>(count);
    if (sum != n * (n - 1) / 2 || Item::live != 0 || smart_detail::liveObjects != 0 ||
        smart_detail::liveBytes != 0 || smart_detail::first)
        throw std::runtime_error("benchmark checksum or cleanup failed");
    return {elapsed.count(), bytes};
}

}

int runBenchmark() {
    Row rows[] = {{4, {}, {}}, {64, {}, {}}, {1024, {}, {}}, {4096, {}, {}},
                  {10000, {}, {}}, {100000, {}, {}}, {1000000, {}, {}}};
    for (auto& row : rows) {
        // Прогрев выполняется до замера. Порядок вариантов чередуется.
        measure<false>(row.count);
        measure<true>(row.count);
        constexpr int repeats = 7;
        double raw[repeats], smart[repeats];
        for (int i = 0; i < repeats; ++i) {
            if (i % 2 == 0) {
                row.raw = measure<false>(row.count);
                row.smart = measure<true>(row.count);
            } else {
                row.smart = measure<true>(row.count);
                row.raw = measure<false>(row.count);
            }
            raw[i] = row.raw.micros;
            smart[i] = row.smart.micros;
        }
        std::sort(raw, raw + repeats);
        std::sort(smart, smart + repeats);
        row.raw.micros = raw[repeats / 2];
        row.smart.micros = smart[repeats / 2];
    }

    writeReport(rows, sizeof(rows) / sizeof(rows[0]));
    return 0;
}
