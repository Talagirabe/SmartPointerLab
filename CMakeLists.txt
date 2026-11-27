cmake_minimum_required(VERSION 3.16)
project(SmartPointerLab LANGUAGES CXX)
add_executable(lab
    main.cpp
    bench/benchmark.cpp
    bench/report.cpp
    tests/test_main.cpp
    tests/smrt_ptr_tests.cpp
    tests/unq_ptr_tests.cpp
    tests/shrd_ptr_tests.cpp
    tests/memory_span_tests.cpp
    tests/ms_ptr_tests.cpp
)
target_include_directories(lab PRIVATE src)
target_compile_features(lab PRIVATE cxx_std_17)
if(MSVC)
    target_compile_options(lab PRIVATE /utf-8)
endif()
enable_testing()
foreach(suite SmrtPtr UnqPtr ShrdPtr MemorySpan MsPtr)
    add_test(NAME ${suite} COMMAND lab --test ${suite})
endforeach()
