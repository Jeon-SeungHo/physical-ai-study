# 2026-12-10 · C++ 빌드: 컴파일, 링크, CMake

## 오늘 배운 것 3줄

1. C++은 실행 전에 통째로 기계어로 번역(컴파일)한다. 소스를 고치면 다시 빌드해야 반영된다.
2. 빌드는 `.cpp` → 전처리·컴파일 → `.o` → 링크 → 실행파일. 컴파일은 파일마다, 링크는 한 번에.
3. CMake는 빌드 방법을 `CMakeLists.txt`에 적어 두고 바뀐 파일만 다시 빌드한다. colcon은 그 위에서 ROS2 패키지 순서를 관리한다.

## 1. 컴파일 언어와 인터프리터

| | C++ | Python |
| --- | --- | --- |
| 실행 방식 | 미리 번역해 둔 실행파일 실행 | 실행하면서 처리 |
| 타입 오류 | 빌드 때 발견 (로봇 출발 전) | 그 줄에 도착해야 발견 (주행 중) |
| `1.0` 하나의 크기 | 8바이트 | 24바이트 |
| 로봇에서 맡는 일 | 모터 제어, 드라이버, 1ms 제어 | 분석, AI, 검증, 자동화 |

## 2. 헤더와 소스, 그리고 두 종류의 에러

- 헤더(`.hpp`)는 선언(메뉴판), 소스(`.cpp`)는 정의(주방). 쓰는 쪽은 선언만 알면 컴파일된다.
- **컴파일 에러**: `파일:줄:칸: error:`. 세미콜론 누락은 다음 줄에 표시될 수 있다. 첫 번째 error부터 고친다.
- **링크 에러**: `undefined reference`. 선언은 있는데 정의(`.o`)가 빠졌다.

```bash
mkdir -p /tmp/til-build && cd /tmp/til-build
cat > stop_distance.hpp <<'CPP'
#pragma once
double computeStopDistance(double speed, double decel);   // 선언: ; 로 끝, 본문 없음
CPP
cat > stop_distance.cpp <<'CPP'
#include "stop_distance.hpp"
double computeStopDistance(double speed, double decel) {  // 정의
    return speed * speed / (2.0 * decel);
}
CPP
cat > main.cpp <<'CPP'
#include <iostream>
#include "stop_distance.hpp"
int main() {
    double speed = 1.2;
    double decel = 1.5;
    std::cout << "정지거리: " << computeStopDistance(speed, decel) << " m\n";
    return 0;
}
CPP

g++ -Wall -std=c++17 -c main.cpp -o main.o                     # 컴파일만 (-c)
g++ -Wall -std=c++17 -c stop_distance.cpp -o stop_distance.o
g++ main.o stop_distance.o -o stop_distance && ./stop_distance  # 링크 → 정지거리: 0.48 m

g++ main.o -o broken 2>&1 | grep -o 'undefined reference.*'    # .o를 빼면 링크 에러
```

정지거리 = 속도² ÷ (2 × 감속도). 1.2² ÷ 3 = 0.48m. 속도를 두 배(2.4)로 하면 1.92m, 네 배가 된다.

## 3. CMake

```bash
cd /tmp/til-build
cat > CMakeLists.txt <<'CMAKE'
cmake_minimum_required(VERSION 3.16)
project(stop_distance_project LANGUAGES CXX)
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
add_executable(stop_distance_cmake main.cpp stop_distance.cpp)   # 헤더는 안 적는다
target_compile_options(stop_distance_cmake PRIVATE -Wall)
CMAKE

cmake -S . -B build > /dev/null                 # 설정: 처음 한 번
cmake --build build | grep -E 'Building|Linking'
./build/stop_distance_cmake                     # 정지거리: 0.48 m

sed -i 's/1.2;/2.4;/' main.cpp                  # main.cpp만 수정
cmake --build build | grep -E 'Building|Linking'   # main.cpp만 다시 컴파일 (증분 빌드)
./build/stop_distance_cmake                     # 정지거리: 1.92 m
```

| 도구 | 범위 | 하는 일 |
| --- | --- | --- |
| `g++` | 파일 | 컴파일과 링크 |
| CMake | 패키지 하나 | 빌드 방법 설정, 바뀐 것만 다시 빌드 |
| colcon | 패키지 여러 개 | 의존성 순서대로 빌드 (ROS2) |

정적 라이브러리(`.a`)는 링크 때 실행파일에 복사되고, 동적 라이브러리(`.so`)는 실행할 때 찾아 연결한다.

## 다음에 확인할 것

- [ ] 헤더 하나만 고치면 그 헤더를 쓰는 `.cpp`가 모두 다시 컴파일되는지 확인
- [ ] UE5(MSVC)의 링크 에러 `LNK2019`와 `Build.cs` 모듈 의존성의 관계 정리
