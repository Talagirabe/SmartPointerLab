#include "sequence.hpp"
#include "check.hpp"

namespace {
struct Left { int left = 3; };
struct Base { int value = 42; };
struct Derived : Left, Base {
    static inline int destroyed = 0;
    ~Derived() { ++destroyed; }
};
struct Throws {
    Throws() { throw std::runtime_error("constructor failure"); }
};

static_assert(std::is_convertible_v<SmrtPtr<Derived>, SmrtPtr<Base>>);
static_assert(std::is_assignable_v<SmrtPtr<Base>&, SmrtPtr<Derived>>);
static_assert(std::is_convertible_v<SmrtPtr<Base>, SmrtPtr<const Base>>);
static_assert(!std::is_convertible_v<SmrtPtr<Base>, SmrtPtr<Derived>>);
static_assert(!std::is_assignable_v<SmrtPtr<Base>&, SmrtPtr<int>>);

}
void testSmrtPtr() {
    SmrtPtr<int> empty;
    check(!empty && empty.get() == nullptr && empty.use_count() == 0, "empty pointer");
    checkThrows<std::logic_error>([&] { (void)*empty; }, "empty dereference");

    auto derived = makeSmrt<Derived>();
    auto* address = static_cast<Base*>(derived.get());
    SmrtPtr<Base> base = derived;
    check(base.get() == address && base->value == 42, "base subobject address");
    check(derived.use_count() == 2, "conversion shares ownership");
    auto& same = base;
    base = same;
    base = std::move(same);
    check(base.use_count() == 2, "self-assignment");
    SmrtPtr<const Base> moved;
    moved = std::move(derived);
    check(!derived && moved.use_count() == 2 && moved.get() == address, "converting move");
    base.reset();
    check(Derived::destroyed == 0 && moved.use_count() == 1, "remaining owner");
    moved.reset();
    check(Derived::destroyed == 1, "actual derived destructor runs once");

    auto retained = makeSmrt<int>(-1);
    {
        Sequence<int> sequence;
        checkThrows<std::out_of_range>([&] { sequence.at(0); }, "empty sequence index");
        for (int i = 0; i < 257; ++i) sequence.push(makeSmrt<int>(i));
        for (int i = 0; i < 257; ++i)
            check(*sequence.at(i) == i, "sequence element after growth");
        checkThrows<std::out_of_range>([&] { sequence.at(sequence.size()); }, "end index");
        retained = sequence.at(128);
        check(retained.use_count() == 2, "sequence shares ownership");
    }
    check(*retained == 128 && retained.use_count() == 1, "owner outlives sequence");
    checkThrows<std::runtime_error>([] { makeSmrt<Throws>(); }, "throwing constructor");
    check(smart_detail::liveObjects == 1, "failed constructor keeps registry consistent");
    retained.reset();
    check(!smart_detail::first && smart_detail::liveObjects == 0 &&
          smart_detail::liveBytes == 0, "registry empty after release");
}
