#include "ShrdPtr.h"
#include "check.hpp"
#include "ownership_fixture.hpp"

static_assert(std::is_assignable_v<ShrdPtr<Base>&, const ShrdPtr<Derived>&>);
static_assert(!std::is_constructible_v<ShrdPtr<Derived>, ShrdPtr<Base>>);
static_assert(!std::is_constructible_v<ShrdPtr<Base[]>, ShrdPtr<Derived[]>>);

void testShrdPtr() {
    const auto before = Derived::destroyed;
    UnqPtr<Derived> owner(new Derived);
    Base* view = owner.get();
    ShrdPtr<Derived> derived(std::move(owner));
    check(!owner.get() && derived.use_count() == 1, "ShrdPtr takes sole owner");
    ShrdPtr<Base> base = derived;
    ShrdPtr<const Base> last;
    last = std::move(base);
    check(!base.get() && last.get() == view && last.use_count() == 2,
          "ShrdPtr converting copy and move");
    derived.reset(new Derived);
    check(last.use_count() == 1 && Derived::destroyed == before, "ShrdPtr keeps old owner");
    last.reset();
    check(Derived::destroyed == before + 1, "ShrdPtr destroys original type");
    derived.reset();

    {
        ShrdPtr<Derived[]> array(new Derived[3]);
        auto copy = array;
        copy[1].value = 7;
        check(array[1].value == 7 && copy.use_count() == 2, "ShrdPtr shares array");
    }
    check(Derived::destroyed == before + 5, "ShrdPtr destroys array once");
}
