#pragma once

#include <cstddef>

struct Sample {
    double micros;
    std::size_t bytes;
};

struct Row {
    std::size_t count;
    Sample raw;
    Sample smart;
};

void writeReport(const Row* rows, std::size_t count);
