#pragma once

struct FirstBase { int first = 1; };
struct Base { int value = 42; };
struct Derived : FirstBase, Base {
    inline static int destroyed = 0;
    ~Derived() { ++destroyed; }
};
