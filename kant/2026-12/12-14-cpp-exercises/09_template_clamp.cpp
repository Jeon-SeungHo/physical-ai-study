#include <algorithm>
#include <iostream>
#include <map>
#include <memory>
#include <numeric>
#include <optional>
#include <string>
#include <vector>

// 문제: int와 double에 같이 쓰는 범위 제한 함수를 만든다.
template <class T>
T clamp_value(T v, T lo, T hi) {   // 풀이
    if (v < lo) return lo;
    if (v > hi) return hi;
    return v;
}
int main() {
    std::cout << clamp_value(1.7, -1.0, 1.0) << '\n';
    std::cout << clamp_value(300, 0, 255) << '\n';
}
