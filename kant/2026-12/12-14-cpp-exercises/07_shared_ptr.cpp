#include <algorithm>
#include <iostream>
#include <map>
#include <memory>
#include <numeric>
#include <optional>
#include <string>
#include <vector>

// 문제: 같은 데이터를 함께 소유하고, 주인 수의 변화를 확인한다.
int main() {
    auto a = std::make_shared<int>(42);
    std::shared_ptr<int> b = a;   // 풀이: 새로 만들지 않고 복사해 공유
    std::cout << a.use_count() << ',' << (a.get() == b.get()) << '\n';
    b.reset();
    std::cout << a.use_count() << '\n';
    a.reset();                    // 풀이: 마지막 주인 해제
    std::cout << a.use_count() << '\n';
}
