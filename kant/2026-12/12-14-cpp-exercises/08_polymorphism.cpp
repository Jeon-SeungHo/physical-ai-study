#include <algorithm>
#include <iostream>
#include <map>
#include <memory>
#include <numeric>
#include <optional>
#include <string>
#include <vector>

// 문제: 새 센서를 추가해도 읽는 루프는 고치지 않는다.
struct Sensor {
    virtual ~Sensor() = default;
    virtual std::vector<double> read() const = 0;
};
struct Lidar : Sensor {
    std::vector<double> read() const override { return {0.4, 1.2, 0.8, 2.5}; }
};
struct Imu : Sensor {
    std::vector<double> read() const override { return {0.2}; }   // 풀이: 구현
};
int main() {
    std::vector<std::unique_ptr<Sensor>> sensors;
    sensors.push_back(std::make_unique<Lidar>());
    sensors.push_back(std::make_unique<Imu>());                   // 풀이: 등록
    for (const auto& s : sensors) std::cout << s->read().size() << '\n';
}
