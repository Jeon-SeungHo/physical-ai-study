#include <algorithm>
#include <iostream>
#include <map>
#include <memory>
#include <numeric>
#include <optional>
#include <string>
#include <vector>

// 문제: 일찍 return해도 자원이 반드시 정리되게 한다.
struct Guard {
    Guard() { std::cout << "acquire\n"; }
    ~Guard() { std::cout << "release\n"; }   // 풀이: 소멸자에서 해제
    Guard(const Guard&) = delete;
    Guard& operator=(const Guard&) = delete;
};
void run(bool early) {
    Guard g;
    if (early) return;                       // 풀이: 조기 반환
    std::cout << "work\n";
}
int main() {
    run(false);
    run(true);
}
