#include <algorithm>
#include <iostream>
#include <map>
#include <memory>
#include <numeric>
#include <optional>
#include <string>
#include <vector>

// 문제: 포인터를 통해 a만 바꾼다. b는 그대로여야 한다.
int main() {
    int a = 10, b = 10;
    int* p = &a;
    *p = 20;   // 풀이: 역참조해서 대상(a)에 대입
    std::cout << a << ',' << b << '\n';
}
