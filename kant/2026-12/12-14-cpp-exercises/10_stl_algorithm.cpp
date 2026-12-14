#include <algorithm>
#include <iostream>
#include <map>
#include <memory>
#include <numeric>
#include <optional>
#include <string>
#include <vector>

// 문제: 최소 거리와 1m 미만 측정 개수를 구한다.
int main() {
    const std::vector<double> scan{0.4, 1.2, 0.8, 2.5};
    auto nearest = std::min_element(scan.begin(), scan.end());   // 풀이
    auto close = std::count_if(scan.begin(), scan.end(),
                               [](double d) { return d < 1.0; });
    if (nearest != scan.end()) std::cout << *nearest << ',' << close << '\n';
}
