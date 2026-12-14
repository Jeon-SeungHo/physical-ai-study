#include <algorithm>
#include <iostream>
#include <map>
#include <memory>
#include <numeric>
#include <optional>
#include <string>
#include <vector>

// 문제: 단독 소유 객체를 만들고 원하는 시점에 정리한다.
struct Motor {
    int id;
    explicit Motor(int i) : id(i) { std::cout << "create\n"; }
    ~Motor() { std::cout << "destroy\n"; }
};
std::unique_ptr<Motor> make_motor() {
    return std::make_unique<Motor>(7);   // 풀이: make_unique
}
int main() {
    auto owner = make_motor();
    std::cout << owner->id << '\n';
    owner.reset();                       // 풀이: 지금 정리
    std::cout << (owner == nullptr) << '\n';
}
