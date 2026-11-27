#include <exception>
#include <iostream>
#include <string_view>

int runBenchmark();
void runFunctionalTests(std::string_view selection = {});

int main(int argc, char** argv) {
    try {
        const std::string_view option = argc >= 2 ? argv[1] : "";
        if (argc == 1) {
            runFunctionalTests();
            return runBenchmark();
        }
        if (option == "--test" && argc <= 3) {
            runFunctionalTests(argc == 3 ? argv[2] : "");
            return 0;
        }
        if (option == "--bench" && argc == 2) return runBenchmark();
        std::cerr << "Usage: lab [--test [suite]|--bench]\n";
        return 2;
    } catch (const std::exception& error) {
        std::cerr << error.what() << '\n';
        return 1;
    }
}

