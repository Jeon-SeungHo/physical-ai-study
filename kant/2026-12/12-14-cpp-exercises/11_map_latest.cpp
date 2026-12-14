#include <algorithm>
#include <iostream>
#include <map>
#include <memory>
#include <numeric>
#include <optional>
#include <string>
#include <vector>

// 문제: 이름별 최신값을 갱신하고, 없는 키는 만들지 않고 조회한다.
int main() {
    std::map<std::string, double> latest;
    latest["battery"] = 12.2;
    latest["scan_min"] = 0.4;
    latest["battery"] = 11.8;                                    // 풀이: 덮어쓰기
    bool found = latest.find("yaw") != latest.end();             // 풀이: find
    std::cout << latest["battery"] << ',' << found << ',' << latest.size() << '\n';
}
