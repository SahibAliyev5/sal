#include "vector.hpp"

#include <cassert>
#include <cstddef>
#include <iostream>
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

} // namespace

int main() {
    test_traits();
    test_constructors();
    test_copy();
    test_move_and_swap();
    test_lifetime();
    test_exception_safety();

    std::cout << "ok\n";
    return 0;
}
