#include "print.hpp"

#include <map>
#include <set>
#include <tuple>
#include <vector>

struct Custom {
    int a;
    void do_print() const {
        print("Custom{", a, "}");
    }
};

int main() {
    print(1, 2.5, "hello");

    std::string s = "world";
    std::string_view sv = "view";
    print('x', s, sv);

    std::vector<int> v{1, 2, 3};
    std::set<std::string> st{"aa", "bb"};
    print(v);
    print(st);

    std::map<std::string, std::optional<int>> m{{"a", 1}, {"b", std::nullopt}};
    print(m);

    auto tup = std::make_tuple(1, std::string("hi"), 'z');
    print(tup);

    std::optional<int> op = 42;
    std::variant<int, std::string> var = std::string("vv");
    print(op, var);

    Custom c{7};
    print(c);

    print(true, false, nullptr);
    return 0;
}
