#include <algorithm>
#include <iostream>
#include <map>
#include <memory>
#include <numeric>
#include <optional>
#include <string>
#include <vector>

// 문제: 대상이 없을 수 있는 포인터를 안전하게 읽는다.
std::optional<int> read(const int* p) {
    if (p == nullptr) return std::nullopt;   // 풀이: 먼저 null 확인
    return *p;
}
void print(std::optional<int> v) {
    if (v) std::cout << *v << '\n';
    else std::cout << "ABSENT\n";
}
int main() {
    int value = 42;
    print(read(&value));
    print(read(nullptr));
}
