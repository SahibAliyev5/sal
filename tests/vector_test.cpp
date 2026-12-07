#include "vector.hpp"

#include <algorithm>
#include <cassert>
#include <cstddef>
#include <iostream>
#include <memory>
#include <numeric>
#include <stdexcept>
#include <string>
#include <type_traits>
#include <utility>

namespace {

struct Tracked {
    static constexpr unsigned kAlive = 0x12345678u;
    static constexpr unsigned kDead  = 0xDEADDEADu;

    static inline int alive = 0;
    static inline int throw_after = -1;
    static inline bool throw_int = false;

    unsigned state = kAlive;
    int value = 0;

    static void reset() {
        throw_after = -1;
        throw_int = false;
    }

    static void tick() {
        if (throw_after == 0) {
            throw_after = -1;
            if (throw_int) {
                throw_int = false;
                throw 42;
            }
            throw std::runtime_error("Tracked");
        }
        if (throw_after > 0) {
            --throw_after;
        }
    }

    Tracked() {
        tick();
        state = kAlive;
        ++alive;
    }

    Tracked(Tracked const& other) {
        assert(other.state == kAlive);
        tick();
        state = kAlive;
        value = other.value;
        ++alive;
    }

    Tracked& operator=(Tracked const& other) {
        assert(state == kAlive);
        assert(other.state == kAlive);
        tick();
        value = other.value;
        return *this;
    }

    ~Tracked() {
        assert(state == kAlive);
        state = kDead;
        --alive;
        assert(alive >= 0);
    }
};

std::string make_str(std::size_t i) {
    return std::string(48, 'a') + std::to_string(i);
}

void test_traits() {
    static_assert(std::is_nothrow_default_constructible_v<sal::vector<int>>);
    static_assert(std::is_nothrow_move_constructible_v<sal::vector<int>>);
    static_assert(std::is_nothrow_move_assignable_v<sal::vector<int>>);
    static_assert(std::is_nothrow_destructible_v<sal::vector<int>>);
    static_assert(!std::is_convertible_v<std::size_t, sal::vector<int>>);

    static_assert(std::is_same_v<decltype(std::declval<sal::vector<int>&>()[0]), int&>);
    static_assert(std::is_same_v<decltype(std::declval<sal::vector<int> const&>()[0]), int const&>);
}

void test_constructors() {
    sal::vector<int> empty_ints;
    assert(empty_ints.size() == 0);
    assert(empty_ints.capacity() == 0);
    assert(empty_ints.empty());

    sal::vector<std::string> zero_strs(0);
    assert(zero_strs.size() == 0);
    assert(zero_strs.capacity() == 0);
    assert(zero_strs.empty());

    sal::vector<int> ints(16);
    assert(ints.size() == 16);
    assert(ints.capacity() >= 16);
    assert(!ints.empty());
    for (std::size_t i = 0; i < ints.size(); ++i) {
        assert(ints[i] == 0);
        ints[i] = static_cast<int>(i * 7 + 1);
    }

    sal::vector<int> const& cints = ints;
    for (std::size_t i = 0; i < cints.size(); ++i) {
        assert(cints[i] == static_cast<int>(i * 7 + 1));
    }

    sal::vector<std::string> strs(6);
    for (std::size_t i = 0; i < strs.size(); ++i) {
        assert(strs[i].empty());
        strs[i] = make_str(i);
    }
    sal::vector<std::string> const& cstrs = strs;
    for (std::size_t i = 0; i < cstrs.size(); ++i) {
        assert(cstrs[i] == make_str(i));
    }
}

void test_copy() {
    {
        sal::vector<std::string> empty;
        sal::vector<std::string> copy(empty);
        assert(copy.empty() && copy.capacity() == 0);
    }

    {
        sal::vector<std::string> orig(5);
        for (std::size_t i = 0; i < orig.size(); ++i) {
            orig[i] = make_str(i);
        }

        sal::vector<std::string> const& corig = orig;
        sal::vector<std::string> copy(corig);
        assert(copy.size() == orig.size());
        for (std::size_t i = 0; i < copy.size(); ++i) {
            assert(copy[i] == make_str(i));
        }

        copy[0] = make_str(999);
        assert(orig[0] == make_str(0));
    }

    {
        sal::vector<std::string> a(5);
        for (std::size_t i = 0; i < a.size(); ++i) {
            a[i] = make_str(i);
        }

        sal::vector<std::string> b(2);
        b[0] = make_str(100);
        b[1] = make_str(101);

        b = a;
        assert(b.size() == 5);
        for (std::size_t i = 0; i < b.size(); ++i) {
            assert(b[i] == make_str(i));
        }

        sal::vector<std::string> small(1);
        small[0] = make_str(999);
        b = small;
        assert(b.size() == 1 && b[0] == make_str(999));

        sal::vector<std::string> empty;
        b = empty;
        assert(b.empty() && b.capacity() == 0);

        b = a;
        assert(b.size() == 5 && b[4] == make_str(4));

        sal::vector<std::string>& alias = b;
        b = alias;
        assert(b.size() == 5);
        for (std::size_t i = 0; i < b.size(); ++i) {
            assert(b[i] == make_str(i));
        }

        sal::vector<std::string> c;
        sal::vector<std::string> d;
        d = c = small;
        assert(c.size() == 1 && c[0] == make_str(999));
        assert(d.size() == 1 && d[0] == make_str(999));
    }
}

void test_move_and_swap() {
    {
        sal::vector<std::string> empty;
        sal::vector<std::string> moved(std::move(empty));
        assert(moved.empty() && moved.capacity() == 0);
        assert(empty.empty() && empty.capacity() == 0);
    }

    {
        sal::vector<std::string> src(4);
        for (std::size_t i = 0; i < src.size(); ++i) {
            src[i] = make_str(i);
        }

        sal::vector<std::string> dst(std::move(src));
        assert(dst.size() == 4);
        for (std::size_t i = 0; i < dst.size(); ++i) {
            assert(dst[i] == make_str(i));
        }
        assert(src.empty() && src.capacity() == 0);

        src = dst;
        assert(src.size() == 4 && src[3] == make_str(3));
    }

    {
        sal::vector<std::string> a(3);
        for (std::size_t i = 0; i < a.size(); ++i) {
            a[i] = make_str(i + 10);
        }

        sal::vector<std::string> b(5);
        for (std::size_t i = 0; i < b.size(); ++i) {
            b[i] = make_str(i + 20);
        }

        b = std::move(a);
        assert(b.size() == 3);
        for (std::size_t i = 0; i < b.size(); ++i) {
            assert(b[i] == make_str(i + 10));
        }
        assert(a.empty() && a.capacity() == 0);

        sal::vector<std::string>& alias = b;
        b = std::move(alias);
        assert(b.size() == 3);
        for (std::size_t i = 0; i < b.size(); ++i) {
            assert(b[i] == make_str(i + 10));
        }

        sal::vector<std::string> empty;
        b = std::move(empty);
        assert(b.empty() && b.capacity() == 0);
    }

    {
        sal::vector<std::string> x(2);
        x[0] = make_str(1);
        x[1] = make_str(2);

        sal::vector<std::string> y(3);
        y[0] = make_str(7);
        y[1] = make_str(8);
        y[2] = make_str(9);

        x.swap(y);
        assert(x.size() == 3 && x[0] == make_str(7) && x[2] == make_str(9));
        assert(y.size() == 2 && y[0] == make_str(1) && y[1] == make_str(2));

        x.swap(x);
        assert(x.size() == 3 && x[1] == make_str(8));
    }
}

void test_lifetime() {
    Tracked::reset();
    assert(Tracked::alive == 0);

    {
        sal::vector<Tracked> a(4);
        assert(Tracked::alive == 4);

        sal::vector<Tracked> b(7);
        assert(Tracked::alive == 11);

        // Old elements of b must be destroyed immediately on move assignment.
        b = std::move(a);
        assert(b.size() == 4 && a.empty());
        assert(Tracked::alive == 4);

        sal::vector<Tracked> c(b);
        assert(Tracked::alive == 8);

        sal::vector<Tracked> empty;
        c = empty;
        assert(Tracked::alive == 4);
    }

    assert(Tracked::alive == 0);
}

void test_exception_safety() {
    Tracked::reset();
    assert(Tracked::alive == 0);

    {
        bool threw = false;
        Tracked::throw_after = 2;
        try {
            sal::vector<Tracked> v(5);
        } catch (std::runtime_error const&) {
            threw = true;
        }
        assert(threw && Tracked::alive == 0);
    }

    {
        bool threw = false;
        Tracked::throw_after = 3;
        Tracked::throw_int = true;
        try {
            sal::vector<Tracked> v(6);
        } catch (int code) {
            assert(code == 42);
            threw = true;
        }
        assert(threw && Tracked::alive == 0);
    }

    {
        sal::vector<Tracked> src(5);
        for (std::size_t i = 0; i < src.size(); ++i) {
            src[i].value = static_cast<int>(i + 100);
        }

        bool threw = false;
        Tracked::throw_after = 2;
        try {
            sal::vector<Tracked> copy(src);
        } catch (std::runtime_error const&) {
            threw = true;
        }
        assert(threw && Tracked::alive == 5);
    }
    assert(Tracked::alive == 0);

    {
        sal::vector<Tracked> src(4);
        bool threw = false;
        Tracked::throw_after = 1;
        Tracked::throw_int = true;
        try {
            sal::vector<Tracked> copy(src);
        } catch (int code) {
            assert(code == 42);
            threw = true;
        }
        assert(threw && Tracked::alive == 4);
    }
    assert(Tracked::alive == 0);

    {
        sal::vector<Tracked> dst(3);
        for (std::size_t i = 0; i < dst.size(); ++i) {
            dst[i].value = static_cast<int>(i + 10);
        }

        sal::vector<Tracked> src(5);
        for (std::size_t i = 0; i < src.size(); ++i) {
            src[i].value = static_cast<int>(i + 50);
        }

        bool threw = false;
        Tracked::throw_after = 2;
        try {
            dst = src;
        } catch (std::runtime_error const&) {
            threw = true;
        }
        assert(threw);
        assert(Tracked::alive == 8);
        assert(dst.size() == 3);
        for (std::size_t i = 0; i < dst.size(); ++i) {
            assert(dst[i].value == static_cast<int>(i + 10));
        }
    }
    assert(Tracked::alive == 0);
    Tracked::reset();
}

struct NoDefault {
    static inline int alive = 0;
    int value;

    NoDefault() = delete;
    explicit NoDefault(int v) : value(v) { ++alive; }
    NoDefault(NoDefault const& o) : value(o.value) { ++alive; }
    NoDefault(NoDefault&& o) noexcept : value(o.value) { ++alive; }
    NoDefault& operator=(NoDefault const&) = default;
    NoDefault& operator=(NoDefault&&) noexcept = default;
    ~NoDefault() { --alive; assert(alive >= 0); }
};

struct Pair {
    int a;
    int b;
};

struct MoveOnly {
    static inline int alive = 0;
    int value;

    MoveOnly() = delete;
    explicit MoveOnly(int v) : value(v) { ++alive; }
    MoveOnly(MoveOnly const&) = delete;
    MoveOnly& operator=(MoveOnly const&) = delete;
    MoveOnly(MoveOnly&& o) noexcept : value(o.value) { o.value = -1; ++alive; }
    MoveOnly& operator=(MoveOnly&& o) noexcept { value = o.value; o.value = -1; return *this; }
    ~MoveOnly() { --alive; assert(alive >= 0); }
};

struct CopyOnly {
    static inline int alive = 0;
    int value;

    CopyOnly() = delete;
    explicit CopyOnly(int v) : value(v) { ++alive; }
    CopyOnly(CopyOnly const& o) : value(o.value) { ++alive; }
    CopyOnly& operator=(CopyOnly const&) = default;
    CopyOnly(CopyOnly&&) = delete;
    CopyOnly& operator=(CopyOnly&&) = delete;
    ~CopyOnly() { --alive; assert(alive >= 0); }
};

struct Counted {
    static inline int copies = 0;
    static inline int moves = 0;
    int value = 0;

    static void reset() { copies = 0; moves = 0; }
    explicit Counted(int v = 0) : value(v) {}
    Counted(Counted const& o) : value(o.value) { ++copies; }
    Counted(Counted&& o) noexcept : value(o.value) { ++moves; }
    Counted& operator=(Counted const&) = default;
    Counted& operator=(Counted&&) noexcept = default;
};

struct ThrowingMove {
    static constexpr unsigned kAlive = 0x23456789u;
    static constexpr unsigned kDead  = 0xDEADDEADu;

    static inline int alive = 0;
    static inline int copies = 0;
    static inline int moves = 0;
    static inline int throw_after = -1;

    unsigned state = kAlive;
    int value = 0;

    static void reset() {
        copies = 0;
        moves = 0;
        throw_after = -1;
    }

    static void tick() {
        if (throw_after == 0) {
            throw_after = -1;
            throw std::runtime_error("ThrowingMove");
        }
        if (throw_after > 0) {
            --throw_after;
        }
    }

    explicit ThrowingMove(int v) : value(v) { ++alive; }

    ThrowingMove(ThrowingMove const& o) {
        assert(o.state == kAlive);
        tick();
        state = kAlive;
        value = o.value;
        ++copies;
        ++alive;
    }

    ThrowingMove(ThrowingMove&& o) {
        assert(o.state == kAlive);
        tick();
        state = kAlive;
        value = o.value;
        o.value = -1;
        ++moves;
        ++alive;
    }

    ~ThrowingMove() {
        assert(state == kAlive);
        state = kDead;
        --alive;
        assert(alive >= 0);
    }
};

struct ThrowingMoveOnly {
    static constexpr unsigned kAlive = 0x3456789Au;
    static constexpr unsigned kDead  = 0xDEADDEADu;

    static inline int alive = 0;
    static inline int throw_after = -1;

    unsigned state = kAlive;
    int value = 0;

    static void tick() {
        if (throw_after == 0) {
            throw_after = -1;
            throw std::runtime_error("ThrowingMoveOnly");
        }
        if (throw_after > 0) {
            --throw_after;
        }
    }

    explicit ThrowingMoveOnly(int v) : value(v) { ++alive; }
    ThrowingMoveOnly(ThrowingMoveOnly const&) = delete;
    ThrowingMoveOnly& operator=(ThrowingMoveOnly const&) = delete;

    ThrowingMoveOnly(ThrowingMoveOnly&& o) {
        assert(o.state == kAlive);
        tick();
        state = kAlive;
        value = o.value;
        o.value = -1;
        ++alive;
    }

    ~ThrowingMoveOnly() {
        assert(state == kAlive);
        state = kDead;
        --alive;
        assert(alive >= 0);
    }
};

void test_reserve_pop_clear() {
    {
        sal::vector<std::string> v;
        v.reserve(0);
        assert(v.empty() && v.capacity() == 0);

        v.reserve(8);
        assert(v.empty() && v.capacity() == 8);

        v.push_back(make_str(0));
        v.push_back(make_str(1));
        std::string const* p0 = &v[0];

        // reserve with <= capacity must not shrink or reallocate.
        v.reserve(1);
        v.reserve(8);
        assert(v.capacity() == 8);
        assert(&v[0] == p0);
        assert(v[0] == make_str(0) && v[1] == make_str(1));

        v.reserve(32);
        assert(v.capacity() == 32);
        assert(v.size() == 2);
        assert(v[0] == make_str(0) && v[1] == make_str(1));
    }

    {
        Tracked::reset();
        sal::vector<Tracked> v;
        v.clear();
        assert(v.empty() && v.capacity() == 0);

        v.reserve(4);
        for (int i = 0; i < 4; ++i) {
            Tracked t;
            t.value = i;
            v.push_back(t);
        }
        assert(Tracked::alive == 4);
        std::size_t cap = v.capacity();

        v.pop_back();
        assert(v.size() == 3 && v.capacity() == cap);
        assert(Tracked::alive == 3);

        v.clear();
        assert(v.empty() && v.capacity() == cap);
        assert(Tracked::alive == 0);

        v.clear();
        assert(v.empty() && v.capacity() == cap);

        {
            Tracked t;
            t.value = 77;
            v.push_back(t);
        }
        assert(v.size() == 1 && v[0].value == 77 && Tracked::alive == 1);
    }
    assert(Tracked::alive == 0);
}

void test_push_back_special_types() {
    // Non-default-constructible + braced init
    {
        assert(NoDefault::alive == 0);
        sal::vector<NoDefault> v;
        for (int i = 0; i < 20; ++i) {
            v.push_back(NoDefault(i * 3));
        }
        assert(v.size() == 20 && NoDefault::alive == 20);
        for (std::size_t i = 0; i < v.size(); ++i) {
            assert(v[i].value == static_cast<int>(i * 3));
        }
        v.pop_back();
        assert(v.size() == 19 && NoDefault::alive == 19);
        v.clear();
        assert(v.empty() && NoDefault::alive == 0);

        sal::vector<Pair> pairs;
        pairs.push_back({1, 2});
        pairs.push_back({3, 4});
        assert(pairs.size() == 2 && pairs[0].a == 1 && pairs[1].b == 4);
    }
    assert(NoDefault::alive == 0);

    // Move-only types (custom + std::unique_ptr)
    {
        assert(MoveOnly::alive == 0);
        sal::vector<MoveOnly> v;
        for (int i = 0; i < 20; ++i) {
            v.push_back(MoveOnly(i));
        }
        assert(v.size() == 20 && MoveOnly::alive == 20);
        for (std::size_t i = 0; i < v.size(); ++i) {
            assert(v[i].value == static_cast<int>(i));
        }

        sal::vector<MoveOnly> moved(std::move(v));
        assert(v.empty() && moved.size() == 20 && MoveOnly::alive == 20);

        sal::vector<std::unique_ptr<int>> ptrs;
        for (int i = 0; i < 10; ++i) {
            ptrs.push_back(std::make_unique<int>(i + 10));
        }
        for (std::size_t i = 0; i < ptrs.size(); ++i) {
            assert(*ptrs[i] == static_cast<int>(i + 10));
        }
    }
    assert(MoveOnly::alive == 0);

    // Copy-only type (deleted move constructor)
    {
        assert(CopyOnly::alive == 0);
        sal::vector<CopyOnly> v;
        for (int i = 0; i < 16; ++i) {
            CopyOnly item(i);
            v.push_back(item);
        }
        assert(v.size() == 16 && CopyOnly::alive == 16);
        for (std::size_t i = 0; i < v.size(); ++i) {
            assert(v[i].value == static_cast<int>(i));
        }
    }
    assert(CopyOnly::alive == 0);

    // Exact copy/move counts (no extra pass-by-value moves)
    {
        sal::vector<Counted> v;
        v.reserve(4);
        Counted lval(1);
        Counted rval(2);

        Counted::reset();
        v.push_back(lval);
        assert(Counted::copies == 1 && Counted::moves == 0);

        Counted::reset();
        v.push_back(std::move(rval));
        assert(Counted::copies == 0 && Counted::moves == 1);

        // Reallocation of noexcept-movable type must move, not copy.
        Counted::reset();
        v.reserve(16);
        assert(Counted::copies == 0 && Counted::moves == 2);
    }
}

void test_push_back_aliasing() {
    {
        sal::vector<std::string> v;
        std::string const expected = make_str(42);
        v.push_back(expected);
        for (int i = 0; i < 32; ++i) {
            v.push_back(v[0]);
        }
        assert(v.size() == 33);
        for (std::size_t i = 0; i < v.size(); ++i) {
            assert(v[i] == expected);
        }
    }

    {
        sal::vector<std::string> v;
        v.reserve(2);
        v.push_back(make_str(7));
        v.push_back(make_str(8));
        assert(v.size() == v.capacity());

        v.push_back(std::move(v[0]));
        assert(v.size() == 3);
        assert(v[1] == make_str(8));
        assert(v[2] == make_str(7));
    }
}

void test_growth_exception_safety() {
    // 1. Copyable type with non-noexcept move must copy during relocation,
    //    preserving strong exception safety on throw in both reserve & push_back.
    {
        ThrowingMove::reset();
        assert(ThrowingMove::alive == 0);

        sal::vector<ThrowingMove> v;
        v.reserve(4);
        for (int i = 0; i < 4; ++i) {
            v.push_back(ThrowingMove(i + 10));
        }
        assert(v.size() == 4 && v.capacity() == 4 && ThrowingMove::alive == 4);

        // reserve throws on 3rd copied element
        ThrowingMove::reset();
        ThrowingMove::throw_after = 2;
        bool threw = false;
        try {
            v.reserve(16);
        } catch (std::runtime_error const&) {
            threw = true;
        }
        assert(threw);
        assert(ThrowingMove::moves == 0);
        assert(v.size() == 4 && v.capacity() == 4 && ThrowingMove::alive == 4);
        for (std::size_t i = 0; i < v.size(); ++i) {
            assert(v[i].value == static_cast<int>(i + 10));
        }

        // push_back at capacity: new element itself throws BEFORE relocation
        ThrowingMove extra(99);
        ThrowingMove::reset();
        ThrowingMove::throw_after = 0;
        threw = false;
        try {
            v.push_back(extra);
        } catch (std::runtime_error const&) {
            threw = true;
        }
        assert(threw);
        assert(v.size() == 4 && v.capacity() == 4 && ThrowingMove::alive == 5);
        for (std::size_t i = 0; i < v.size(); ++i) {
            assert(v[i].value == static_cast<int>(i + 10));
        }

        // push_back at capacity: new element succeeds, relocation throws at index 2
        ThrowingMove::reset();
        ThrowingMove::throw_after = 3; // 0: new elem, 1: i=0, 2: i=1, 3: throws at i=2
        threw = false;
        try {
            v.push_back(extra);
        } catch (std::runtime_error const&) {
            threw = true;
        }
        assert(threw);
        assert(ThrowingMove::moves == 0);
        assert(v.size() == 4 && v.capacity() == 4 && ThrowingMove::alive == 5);
        for (std::size_t i = 0; i < v.size(); ++i) {
            assert(v[i].value == static_cast<int>(i + 10));
        }

        // push_back with spare capacity throws
        ThrowingMove::reset();
        v.reserve(8);
        assert(ThrowingMove::moves == 0);
        ThrowingMove::throw_after = 0;
        threw = false;
        try {
            v.push_back(extra);
        } catch (std::runtime_error const&) {
            threw = true;
        }
        assert(threw);
        assert(v.size() == 4 && ThrowingMove::alive == 5);
    }
    assert(ThrowingMove::alive == 0);

    // 2. Move-only type with throwing move: basic guarantee (no leaks, valid dtor).
    {
        ThrowingMoveOnly::throw_after = -1;
        assert(ThrowingMoveOnly::alive == 0);

        sal::vector<ThrowingMoveOnly> v;
        v.reserve(4);
        for (int i = 0; i < 4; ++i) {
            v.push_back(ThrowingMoveOnly(i));
        }
        assert(ThrowingMoveOnly::alive == 4);

        ThrowingMoveOnly::throw_after = 2;
        bool threw = false;
        try {
            v.reserve(8);
        } catch (std::runtime_error const&) {
            threw = true;
        }
        assert(threw);
        assert(v.size() == 4 && v.capacity() == 4);
        assert(ThrowingMoveOnly::alive == 4);
    }
    assert(ThrowingMoveOnly::alive == 0);
    ThrowingMoveOnly::throw_after = -1;
}

void test_accessors_and_iterators() {
    static_assert(std::is_same_v<decltype(std::declval<sal::vector<int>&>().at(0)), int&>);
    static_assert(std::is_same_v<decltype(std::declval<sal::vector<int> const&>().at(0)), int const&>);
    static_assert(!noexcept(std::declval<sal::vector<int>&>().at(0)));
    static_assert(!noexcept(std::declval<sal::vector<int> const&>().at(0)));

    static_assert(std::is_same_v<decltype(std::declval<sal::vector<int>&>().front()), int&>);
    static_assert(std::is_same_v<decltype(std::declval<sal::vector<int> const&>().front()), int const&>);
    static_assert(std::is_same_v<decltype(std::declval<sal::vector<int>&>().back()), int&>);
    static_assert(std::is_same_v<decltype(std::declval<sal::vector<int> const&>().back()), int const&>);

    static_assert(std::is_same_v<decltype(std::declval<sal::vector<int>&>().data()), int*>);
    static_assert(std::is_same_v<decltype(std::declval<sal::vector<int> const&>().data()), int const*>);
    static_assert(noexcept(std::declval<sal::vector<int>&>().data()));
    static_assert(noexcept(std::declval<sal::vector<int> const&>().data()));

    static_assert(std::is_same_v<decltype(std::declval<sal::vector<int>&>().begin()), int*>);
    static_assert(std::is_same_v<decltype(std::declval<sal::vector<int> const&>().begin()), int const*>);
    static_assert(std::is_same_v<decltype(std::declval<sal::vector<int>&>().end()), int*>);
    static_assert(std::is_same_v<decltype(std::declval<sal::vector<int> const&>().end()), int const*>);
    static_assert(std::is_same_v<decltype(std::declval<sal::vector<int>&>().cbegin()), int const*>);
    static_assert(std::is_same_v<decltype(std::declval<sal::vector<int>&>().cend()), int const*>);
    static_assert(noexcept(std::declval<sal::vector<int>&>().begin()));
    static_assert(noexcept(std::declval<sal::vector<int>&>().end()));
    static_assert(noexcept(std::declval<sal::vector<int>&>().cbegin()));
    static_assert(noexcept(std::declval<sal::vector<int>&>().cend()));

    // Empty vector accessors & iterators
    {
        sal::vector<int> v;
        sal::vector<int> const& cv = v;
        assert(v.data() == nullptr && cv.data() == nullptr);
        assert(v.begin() == v.end());
        assert(cv.begin() == cv.end());
        assert(v.cbegin() == v.cend());

        int count = 0;
        for (int x : v) {
            (void)x;
            ++count;
        }
        assert(count == 0);

        bool threw = false;
        try { (void)v.at(0); } catch (std::out_of_range const&) { threw = true; }
        assert(threw);

        threw = false;
        try { (void)cv.at(0); } catch (std::out_of_range const&) { threw = true; }
        assert(threw);
    }

    // at(), front(), back(), data()
    {
        sal::vector<std::string> v;
        v.push_back(make_str(0));
        assert(&v.front() == &v.back());
        assert(&v.front() == v.data());

        v.push_back(make_str(1));
        v.push_back(make_str(2));

        v.at(1) = make_str(10);
        v.front() = make_str(20);
        v.back() = make_str(30);

        sal::vector<std::string> const& cv = v;
        assert(cv.front() == make_str(20));
        assert(cv.at(1) == make_str(10));
        assert(cv.back() == make_str(30));
        for (std::size_t i = 0; i < cv.size(); ++i) {
            assert(cv.data() + i == &cv[i]);
        }

        for (std::size_t bad : {std::size_t{3}, std::size_t{100}, static_cast<std::size_t>(-1)}) {
            bool threw = false;
            try { (void)v.at(bad); } catch (std::out_of_range const&) { threw = true; }
            assert(threw);

            threw = false;
            try { (void)cv.at(bad); } catch (std::out_of_range const&) { threw = true; }
            assert(threw);
        }

        v.pop_back();
        bool threw = false;
        try { (void)v.at(2); } catch (std::out_of_range const&) { threw = true; }
        assert(threw);
    }

    // Range-for and STL algorithms
    {
        sal::vector<int> v;
        for (int x : {5, 1, 4, 2, 3}) {
            v.push_back(x);
        }
        sal::vector<int> const& cv = v;

        assert(v.end() - v.begin() == 5);
        assert(v.cbegin() == cv.begin() && v.cend() == cv.end());

        std::sort(v.begin(), v.end());
        for (std::size_t i = 0; i < v.size(); ++i) {
            assert(v[i] == static_cast<int>(i + 1));
        }

        for (int& x : v) {
            x *= 2;
        }
        assert(std::accumulate(v.cbegin(), v.cend(), 0) == 30);

        std::reverse(v.begin(), v.end());
        int expected = 10;
        for (int const& x : cv) {
            assert(x == expected);
            expected -= 2;
        }
    }
}

struct NothrowMoveThrowingDefault {
    static constexpr unsigned kAlive = 0x456789ABu;
    static constexpr unsigned kDead  = 0xDEADDEADu;

    static inline int alive = 0;
    static inline int throw_after = -1;

    unsigned state = kAlive;
    int value = 0;

    static void tick() {
        if (throw_after == 0) {
            throw_after = -1;
            throw std::runtime_error("NothrowMoveThrowingDefault");
        }
        if (throw_after > 0) {
            --throw_after;
        }
    }

    NothrowMoveThrowingDefault() {
        tick();
        state = kAlive;
        value = 0;
        ++alive;
    }

    explicit NothrowMoveThrowingDefault(int v) : value(v) { ++alive; }

    NothrowMoveThrowingDefault(NothrowMoveThrowingDefault const& o) {
        assert(o.state == kAlive);
        tick();
        state = kAlive;
        value = o.value;
        ++alive;
    }

    NothrowMoveThrowingDefault(NothrowMoveThrowingDefault&& o) noexcept
        : state(kAlive), value(o.value) {
        assert(o.state == kAlive);
        o.value = -1;
        ++alive;
    }

    ~NothrowMoveThrowingDefault() {
        assert(state == kAlive);
        state = kDead;
        --alive;
        assert(alive >= 0);
    }
};

void test_resize() {
    // Empty, value-initialization, shrink, in-place grow, realloc grow
    {
        sal::vector<int> v;
        v.resize(0);
        assert(v.empty() && v.capacity() == 0 && v.data() == nullptr);

        v.resize(5);
        assert(v.size() == 5 && v.capacity() >= 5);
        for (std::size_t i = 0; i < v.size(); ++i) {
            assert(v[i] == 0);
            v[i] = static_cast<int>(i + 1);
        }

        int const* p = v.data();
        std::size_t cap = v.capacity();

        // Same size is a no-op
        v.resize(5);
        assert(v.size() == 5 && v.capacity() == cap && v.data() == p);

        // Shrink preserves capacity and pointer
        v.resize(2);
        assert(v.size() == 2 && v.capacity() == cap && v.data() == p);
        assert(v[0] == 1 && v[1] == 2);

        // Grow within existing capacity must not reallocate
        v.resize(4);
        assert(v.size() == 4 && v.capacity() == cap && v.data() == p);
        assert(v[0] == 1 && v[1] == 2 && v[2] == 0 && v[3] == 0);

        // Grow past capacity
        v.resize(20);
        assert(v.size() == 20 && v.capacity() >= 20);
        assert(v[0] == 1 && v[1] == 2);
        for (std::size_t i = 2; i < v.size(); ++i) {
            assert(v[i] == 0);
        }

        v.resize(0);
        assert(v.empty() && v.capacity() >= 20);
    }

    // Immediate destruction on shrink
    {
        Tracked::reset();
        sal::vector<Tracked> v(6);
        assert(Tracked::alive == 6);
        std::size_t cap = v.capacity();

        v.resize(2);
        assert(v.size() == 2 && v.capacity() == cap && Tracked::alive == 2);

        v.resize(5);
        assert(v.size() == 5 && Tracked::alive == 5);
    }
    assert(Tracked::alive == 0);

    // Move-only default-constructible type with resize(n)
    {
        sal::vector<std::unique_ptr<int>> v;
        v.push_back(std::make_unique<int>(7));
        v.resize(5);
        assert(v.size() == 5 && *v[0] == 7);
        for (std::size_t i = 1; i < v.size(); ++i) {
            assert(v[i] == nullptr);
        }
        v.resize(1);
        assert(v.size() == 1 && *v[0] == 7);
    }

    // Non-default-constructible type with resize(n, value)
    {
        assert(NoDefault::alive == 0);
        sal::vector<NoDefault> v;
        NoDefault fill(42);
        v.resize(0, fill);
        assert(v.empty() && v.capacity() == 0);

        v.resize(4, fill);
        assert(v.size() == 4 && NoDefault::alive == 5);
        for (std::size_t i = 0; i < v.size(); ++i) {
            assert(v[i].value == 42);
        }

        v.resize(2, fill);
        assert(v.size() == 2 && NoDefault::alive == 3);

        NoDefault fill2(99);
        v.resize(4, fill2);
        assert(v.size() == 4 && v[0].value == 42 && v[1].value == 42 && v[2].value == 99 && v[3].value == 99);

        v.resize(10, fill2);
        assert(v.size() == 10 && NoDefault::alive == 12);
        assert(v[0].value == 42 && v[9].value == 99);
    }
    assert(NoDefault::alive == 0);

    // Self-aliasing: v.resize(n, v[0]) across reallocation, in-place grow, and shrink
    {
        sal::vector<std::string> v;
        std::string const s0 = make_str(11);
        v.push_back(s0);
        assert(v.size() == v.capacity());

        // Reallocation grow with alias into old buffer
        v.resize(10, v[0]);
        assert(v.size() == 10);
        for (std::size_t i = 0; i < v.size(); ++i) {
            assert(v[i] == s0);
        }

        // Shrink with alias to destroyed tail element
        v.resize(3, v[9]);
        assert(v.size() == 3);
        for (std::size_t i = 0; i < v.size(); ++i) {
            assert(v[i] == s0);
        }

        // In-place grow with alias
        std::string const* p = v.data();
        v.resize(6, v[1]);
        assert(v.size() == 6 && v.data() == p);
        for (std::size_t i = 0; i < v.size(); ++i) {
            assert(v[i] == s0);
        }
    }
}

void test_resize_exception_safety() {
    // 1. Nothrow-movable type whose T() throws: original elements must NOT be moved-from,
    //    and data()/capacity()/size() must remain unchanged.
    {
        NothrowMoveThrowingDefault::throw_after = -1;
        assert(NothrowMoveThrowingDefault::alive == 0);

        sal::vector<NothrowMoveThrowingDefault> v;
        v.reserve(3);
        for (int i = 0; i < 3; ++i) {
            v.push_back(NothrowMoveThrowingDefault(i + 10));
        }
        assert(v.size() == 3 && v.capacity() == 3);
        NothrowMoveThrowingDefault const* p = v.data();

        // Throw on very first T() during reallocation grow
        NothrowMoveThrowingDefault::throw_after = 0;
        bool threw = false;
        try {
            v.resize(8);
        } catch (std::runtime_error const&) {
            threw = true;
        }
        assert(threw);
        assert(v.size() == 3 && v.capacity() == 3 && v.data() == p);
        assert(NothrowMoveThrowingDefault::alive == 3);
        for (std::size_t i = 0; i < v.size(); ++i) {
            assert(v[i].value == static_cast<int>(i + 10));
        }

        // Throw on 3rd T() during reallocation grow
        NothrowMoveThrowingDefault::throw_after = 2;
        threw = false;
        try {
            v.resize(8);
        } catch (std::runtime_error const&) {
            threw = true;
        }
        assert(threw);
        assert(v.size() == 3 && v.capacity() == 3 && v.data() == p);
        assert(NothrowMoveThrowingDefault::alive == 3);
        for (std::size_t i = 0; i < v.size(); ++i) {
            assert(v[i].value == static_cast<int>(i + 10));
        }

        // Throw during in-place grow (within capacity)
        v.reserve(8);
        p = v.data();
        NothrowMoveThrowingDefault::throw_after = 2;
        threw = false;
        try {
            v.resize(7);
        } catch (std::runtime_error const&) {
            threw = true;
        }
        assert(threw);
        assert(v.size() == 3 && v.capacity() == 8 && v.data() == p);
        assert(NothrowMoveThrowingDefault::alive == 3);
        for (std::size_t i = 0; i < v.size(); ++i) {
            assert(v[i].value == static_cast<int>(i + 10));
        }
    }
    assert(NothrowMoveThrowingDefault::alive == 0);
    NothrowMoveThrowingDefault::throw_after = -1;

    // 2. resize(n, value) throwing during fill copies AND during relocation (ThrowingMove)
    {
        ThrowingMove::reset();
        assert(ThrowingMove::alive == 0);

        sal::vector<ThrowingMove> v;
        v.reserve(3);
        for (int i = 0; i < 3; ++i) {
            v.push_back(ThrowingMove(i + 20));
        }
        ThrowingMove fill(77);
        ThrowingMove const* p = v.data();

        // Throw on 1st fill copy (reallocation path)
        ThrowingMove::reset();
        ThrowingMove::throw_after = 0;
        bool threw = false;
        try {
            v.resize(7, fill);
        } catch (std::runtime_error const&) {
            threw = true;
        }
        assert(threw);
        assert(v.size() == 3 && v.capacity() == 3 && v.data() == p);
        assert(ThrowingMove::alive == 4);
        for (std::size_t i = 0; i < v.size(); ++i) {
            assert(v[i].value == static_cast<int>(i + 20));
        }

        // All 4 fill copies succeed, relocation throws on 2nd copied old element
        ThrowingMove::reset();
        ThrowingMove::throw_after = 5; // 4 fill copies (0..3), 1st reloc (4), throws on 2nd reloc (5)
        threw = false;
        try {
            v.resize(7, fill);
        } catch (std::runtime_error const&) {
            threw = true;
        }
        assert(threw);
        assert(ThrowingMove::moves == 0);
        assert(v.size() == 3 && v.capacity() == 3 && v.data() == p);
        assert(ThrowingMove::alive == 4);
        for (std::size_t i = 0; i < v.size(); ++i) {
            assert(v[i].value == static_cast<int>(i + 20));
        }

        // Grow from empty (size == 0, new_size == 1) throwing immediately
        sal::vector<ThrowingMove> empty;
        ThrowingMove::reset();
        ThrowingMove::throw_after = 0;
        threw = false;
        try {
            empty.resize(1, fill);
        } catch (std::runtime_error const&) {
            threw = true;
        }
        assert(threw);
        assert(empty.empty() && empty.capacity() == 0 && empty.data() == nullptr);
        assert(ThrowingMove::alive == 4);
    }
    assert(ThrowingMove::alive == 0);
    ThrowingMove::reset();
}

} // namespace

int main() {
    test_traits();
    test_constructors();
    test_copy();
    test_move_and_swap();
    test_lifetime();
    test_exception_safety();
    test_reserve_pop_clear();
    test_push_back_special_types();
    test_push_back_aliasing();
    test_growth_exception_safety();
    test_accessors_and_iterators();
    test_resize();
    test_resize_exception_safety();

    std::cout << "ok\n";
    return 0;
}
