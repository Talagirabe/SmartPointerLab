#include <iostream>
#include <stdexcept>
#include <string_view>

void testSmrtPtr();
void testUnqPtr();
void testShrdPtr();
void testMemorySpan();
void testMsPtr();

void runFunctionalTests(std::string_view selection) {
    const struct {
        std::string_view name;
        void (*run)();
    } suites[] = {
        {"SmrtPtr", testSmrtPtr},
        {"UnqPtr", testUnqPtr},
        {"ShrdPtr", testShrdPtr},
        {"MemorySpan", testMemorySpan},
        {"MsPtr", testMsPtr},
    };
    bool ran = false;
    for (const auto& suite : suites) {
        if (selection.empty() || selection == suite.name) {
            suite.run();
            ran = true;
        }
    }
    if (!ran) throw std::invalid_argument("Unknown test suite");
    std::cout << "Functional tests passed\n";
}
