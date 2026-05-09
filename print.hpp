#pragma once

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <iomanip>
#include <iostream>
#include <iterator>
#include <memory>
#include <optional>
#include <string>
#include <string_view>
#include <tuple>
#include <type_traits>
#include <utility>
#include <variant> 

//c++17打印库

namespace _print_detailes
{
    template <class T, class = void>
    struct _printer
    {
        static void print(T const &t)
        {
            std::cout << t;
        }

        using is_default_print = std::true_type;
    };

    // 去除类型的CV修饰符和引用
    template <typename T>
    using _rmcvref_t = std::remove_cv_t<std::remove_reference_t<T>>;

    // -------- 条件判断 (traits / enable_if) --------

    template <class T, class = void>
    struct _is_default_printable : std::false_type {};

    template <typename T>
    struct _is_default_printable<T,
        std::void_t<std::pair<
            typename _printer<T>::is_default_print,
            decltype(std::declval<std::ostream &>() << std::declval<T const &>())>>>
        : std::true_type {};

    template <class T, class = void>
    struct _is_printer_printable : std::true_type {};

    template <typename T>
    struct _is_printer_printable<T, std::void_t<typename _printer<T>::is_default_print>> : std::false_type {};

    // 只要能被printer打印，或者是默认打印类型都是printable
    template <typename T, typename = void>
    struct is_printable : std::disjunction<_is_default_printable<T>, _is_printer_printable<T>> {};

    template <typename T> struct _is_char : std::false_type {};
    template <> struct _is_char<char> : std::true_type {};
    template <> struct _is_char<wchar_t> : std::true_type {};

    template <class T, class U = void, class = void>
    struct _enable_if_char { using not_type = U; };

    template <class T, class U>
    struct _enable_if_char<T, U, std::enable_if_t<_is_char<T>::value>> { using type = U; };

    template <class T, class U = void, class = void>
    struct _enable_if_string { using not_type = U; };

    template <class T, class Alloc, class Traits, class U>
    struct _enable_if_string<std::basic_string<T, Alloc, Traits>, U, typename _enable_if_char<T>::type> { using type = U; };

    template <class T, class Traits, class U>
    struct _enable_if_string<std::basic_string_view<T, Traits>, U, typename _enable_if_char<T>::type> { using type = U; };

    template <class T, class U = void, class = void>
    struct _enable_if_c_str { using not_type = U; };

    template <class T, class U>
    struct _enable_if_c_str<T, U,
        std::enable_if_t<std::is_pointer_v<std::decay_t<T>> &&
        _is_char<std::remove_const_t<std::remove_pointer_t<std::decay_t<T>>>>::value>> { using type = U; };

    template <class T, class U = void, class = void>
    struct _enable_if_tuple { using not_type = U; };

    template <class T, class U>
    struct _enable_if_tuple<T, U, std::void_t<decltype(std::tuple_size<T>::value)>> { using type = U; };

    template <class T, class U = void, class = void>
    struct _enable_if_map { using not_type = U; };

    template <class T, class U>
    struct _enable_if_map<T, U,
        std::enable_if_t<std::is_same_v<typename T::value_type,
        std::pair<typename T::key_type const, typename T::mapped_type>>>> { using type = U; };

    template <class T, class U = void, class = void>
    struct _enable_if_iterable { using not_type = U; };

    template <class T, class U>
    struct _enable_if_iterable<T, U,
        std::void_t<typename std::iterator_traits<
            decltype(std::begin(std::declval<T const &>()))
        >::value_type>> { using type = U; };

    template <class T, class U = void, class = void>
    struct _enable_if_has_print { using not_type = U; };

    template <class T, class U>
    struct _enable_if_has_print<T, U, std::void_t<decltype(std::declval<T const &>().do_print())>> { using type = U; };

    template <class T, class U = void, class = void>
    struct _enable_if_optional { using not_type = U; };

    template <class T, class U>
    struct _enable_if_optional<std::optional<T>, U, void> { using type = U; };

    template <class T, class U = void, class = void>
    struct _enable_if_variant { using not_type = U; };

    template <class... Ts, class U>
    struct _enable_if_variant<std::variant<Ts...>, U, void> { using type = U; };

    // -------- 特例化实现 (按类型分类) --------

    // 自定义 do_print()
    template <class T>
    struct _printer<T, typename _enable_if_has_print<T>::type> {
        static void print(T const &t) { t.do_print(); }
    };

    // 可迭代容器 (非 string / c-string / map)
    template <class T>
    struct _printer<T, typename _enable_if_has_print<T,
        typename _enable_if_iterable<T,
        typename _enable_if_c_str<T,
        typename _enable_if_string<T,
        typename _enable_if_map<T>::not_type>::not_type>::not_type>::type>::not_type> {
        static void print(T const &t) {
            std::cout << "{";
            bool once = false;
            for (auto const &v : t) {
                if (once) {
                    std::cout << ", ";
                } else {
                    once = true;
                }
                _printer<_rmcvref_t<decltype(v)>>::print(v);
            }
            std::cout << "}";
        }
    };

    // tuple
    template <class T>
    struct _printer<T, typename _enable_if_has_print<T,
        typename _enable_if_tuple<T, typename _enable_if_iterable<T>::not_type>::type>::not_type> {
        template <std::size_t... Is>
        static void _unrolled_print(T const &t, std::index_sequence<Is...>) {
            std::cout << "{";
            ((_printer<_rmcvref_t<std::tuple_element_t<Is, T>>>::print(std::get<Is>(t)), std::cout << ", "), ...);
            if constexpr (sizeof...(Is) != 0) {
                _printer<_rmcvref_t<std::tuple_element_t<sizeof...(Is), T>>>::print(std::get<sizeof...(Is)>(t));
            }
            std::cout << "}";
        }

        static void print(T const &t) {
            _unrolled_print(t, std::make_index_sequence<std::max(static_cast<std::size_t>(1), std::tuple_size_v<T>) - 1>{});
        }
    };

    // map 风格
    template <class T>
    struct _printer<T, typename _enable_if_has_print<T, typename _enable_if_map<T>::type>::not_type> {
        static void print(T const &t) {
            std::cout << "{";
            bool once = false;
            for (auto const &[k, v] : t) {
                if (once) {
                    std::cout << ", ";
                } else {
                    once = true;
                }
                _printer<_rmcvref_t<decltype(k)>>::print(k);
                std::cout << ": ";
                _printer<_rmcvref_t<decltype(v)>>::print(v);
            }
            std::cout << "}";
        }
    };

    // string / string_view
    template <class T>
    struct _printer<T, typename _enable_if_string<T>::type> {
        static void print(T const& t) { std::cout << std::quoted(t); }
    };

    // c-string
    template <class T>
    struct _printer<T, typename _enable_if_c_str<T>::type> {
        static void print(T const& t) { std::cout << t; }
    };

    // char / wchar_t
    template <class T>
    struct _printer<T, typename _enable_if_char<T>::type> {
        static void print(T const& t) {
            T s[2] = {t, T('\0')};
            std::cout << std::quoted(s, T('\''));
        }
    };

    // bool
    template <>
    struct _printer<bool, void> {
        static void print(bool const &t) {
            if (t) {
                std::cout << "true";
            } else {
                std::cout << "false";
            }
        }
    };

    // nullptr / nullopt / monostate
    template <>
    struct _printer<std::nullptr_t, void> {
        static void print(std::nullptr_t const &) { std::cout << "nullptr"; }
    };

    template <>
    struct _printer<std::nullopt_t, void> {
        static void print(std::nullopt_t const &) { std::cout << "nullopt"; }
    };

    template <>
    struct _printer<std::monostate, void> {
        static void print(std::monostate const &) { std::cout << "monostate"; }
    };

    // optional
    template <class T>
    struct _printer<T, typename _enable_if_has_print<T, typename _enable_if_optional<T>::type>::not_type> {
        static void print(T const &t) {
            if (t.has_value()) {
                _printer<typename T::value_type>::print(*t);
            } else {
                _printer<std::nullopt_t>::print(std::nullopt);
            }
        }
    };

    // variant
    template <class T>
    struct _printer<T, typename _enable_if_has_print<T, typename _enable_if_variant<T>::type>::not_type> {
        static void print(T const &t) {
            std::visit([](auto const &v) {
                _printer<_rmcvref_t<decltype(v)>>::print(v);
            }, t);
        }
    };

    // -------- 对外接口 --------

    // 输出一个甚至多个基础变量的时候可以直接打印输出，默认换行
    template <typename T0, typename... Ts>
    void print(T0 const &t0, Ts const &...ts)
    {
        _printer<_rmcvref_t<T0>>::print(t0);
        ((std::cout << " ", _printer<_rmcvref_t<Ts>>::print(ts)), ...);
        std::cout << "\n";
    }

    // 不换行
    template <typename T0, typename... Ts>
    void printnl(T0 const &t0, Ts const &...ts)
    {
        _printer<_rmcvref_t<T0>>::print(t0);
        ((std::cout << " ", _printer<_rmcvref_t<Ts>>::print(ts)), ...);
    }

    // os的适配器，将打印内容安全的装入os中
    template <class T, class = void>
    class print_adaptor
    {
        T const &t_;

    public:
        explicit constexpr print_adaptor(T const &t) : t_(t) {}

        // 如果不能特化就打印出地址
        // 右值引用是限制这个重载只接受临时对象，避免不小心把它当成普通流操作符来长期保存或绑定。
        friend std::ostream &operator<<(std::ostream &os, print_adaptor const &&self)
        {
            auto oldflags = os.flags();
            os << "[object 0x" << std::hex
               << reinterpret_cast<uintptr_t>(reinterpret_cast<void const volatile *>(std::addressof(self.t_)))
               << ']';
            os.flags(oldflags);
            return os;
        }
    };

    //可以被默认打印的
    template <class T>
    class print_adaptor<T, std::enable_if_t<is_printable<T>::value>>
    {
        T const &t_;

    public:
        explicit constexpr print_adaptor(T const &t) : t_(t) {}

        friend std::ostream &operator<<(std::ostream &os, print_adaptor const &&self)
        {
            printnl(self.t_);
            return os;
        }

    };

    template <class T>
    explicit print_adaptor(T const &) -> print_adaptor<T>;
}

// 将函数导出作用域，以后在外面用就可以不用加名称空间了；
using _print_detailes::print;
using _print_detailes::printnl;
using _print_detailes::print_adaptor;
using _print_detailes::is_printable;