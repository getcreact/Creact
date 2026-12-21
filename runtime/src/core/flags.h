#ifndef CREACT_CORE_FLAGS_H
#define CREACT_CORE_FLAGS_H

#include <type_traits>

namespace creact {
    template<class E>
    inline constexpr bool kIsFlagSet = false;

    template<class E>
    concept FlagSet = std::is_enum_v<E> && kIsFlagSet<E>;

    template<FlagSet E>
    constexpr E operator|(E a, E b) {
        using U = std::underlying_type_t<E>;

        return static_cast<E>(static_cast<U>(a) | static_cast<U>(b));
    }

    template<FlagSet E>
    constexpr E operator&(E a, E b) {
        using U = std::underlying_type_t<E>;

        return static_cast<E>(static_cast<U>(a) & static_cast<U>(b));
    }

    template<FlagSet E>
    constexpr E operator~(E a) {
        using U = std::underlying_type_t<E>;

        return static_cast<E>(static_cast<U>(~static_cast<U>(a)));
    }

    template<FlagSet E>
    constexpr E &operator|=(E &a, E b) {
        return a = a | b;
    }

    template<FlagSet E>
    constexpr E &operator&=(E &a, E b) {
        return a = a & b;
    }

    template<FlagSet E>
    constexpr bool has(E set, E bits) {
        return (set & bits) != E{};
    }
}

#endif
