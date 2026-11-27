#include "UnqPtr.h"
#include "check.hpp"
#include "ownership_fixture.hpp"

static_assert(!std::is_copy_constructible_v<UnqPtr<int>>);
static_assert(std::is_assignable_v<UnqPtr<Base>&, UnqPtr<Derived>>);
static_assert(!std::is_constructible_v<UnqPtr<Derived>, UnqPtr<Base>>);
static_assert(!std::is_constructible_v<UnqPtr<Base[]>, UnqPtr<Derived[]>>);

void testUnqPtr() {
    const auto before = Derived::destroyed;
    {
        UnqPtr<Derived> source(new Derived);
        Base* view = source.get();
        UnqPtr<Base> destination(new Base);
        destination = std::move(source);
        check(!source.get() && destination.get() == view && destination->value == 42,
              "UnqPtr converting move");
        destination.reset(destination.get());
        check(destination.get() == view, "UnqPtr reset with current pointer");
    }
    check(Derived::destroyed == before + 1, "UnqPtr destroys original type");
    {
        UnqPtr<Derived[]> array(new Derived[3]);
        array[2].value = 7;
        check(array[2].value == 7, "UnqPtr array access");
    }
    check(Derived::destroyed == before + 4, "UnqPtr destroys array");
    UnqPtr<int> number(new int(5));
    int* raw = number.release();
    check(!number.get() && raw && *raw == 5, "UnqPtr release");
    delete raw;
}
