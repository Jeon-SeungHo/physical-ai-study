#include <algorithm>
#include <iostream>
#include <map>
#include <memory>
#include <numeric>
#include <optional>
#include <string>
#include <vector>

// 문제: 호출 사이에 값이 남는 변수와 남지 않는 변수를 비교한다.
void tick() {
    int local = 0;
    static int total = 0;
    ++local;
    ++total;   // 풀이: static 변수도 함께 증가
    std::cout << local << ',' << total << '\n';
}
int main() {
    tick();
    tick();    // 풀이: 두 번 호출해야 차이가 보인다
}
