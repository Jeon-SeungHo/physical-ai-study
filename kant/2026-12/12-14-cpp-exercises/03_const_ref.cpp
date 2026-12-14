#include <algorithm>
#include <iostream>
#include <map>
#include <memory>
#include <numeric>
#include <optional>
#include <string>
#include <vector>

// 문제: 큰 데이터를 복사하지 않고 합계를 구한다.
struct Scan {
    std::vector<int> values;
    static inline int copies = 0;
    explicit Scan(std::vector<int> v) : values(std::move(v)) {}
    Scan(const Scan& other) : values(other.values) { ++copies; }
};
int by_value(Scan s) { return std::accumulate(s.values.begin(), s.values.end(), 0); }
int by_ref(const Scan& s) {   // 풀이: const T&
    return std::accumulate(s.values.begin(), s.values.end(), 0);
}
int main() {
    Scan scan({4, 12, 8, 25});
    int x = by_value(scan);
    std::cout << x << ",copies=" << Scan::copies << '\n';
    Scan::copies = 0;
    int y = by_ref(scan);
    std::cout << y << ",copies=" << Scan::copies << '\n';
}
