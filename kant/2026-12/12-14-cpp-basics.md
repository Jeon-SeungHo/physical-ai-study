# 2026-12-14 · C++ 기초 (메모리, 소유권, 다형성, STL)

## 오늘 배운 것 3줄

1. C++ 코드는 "객체가 어디 있고, 언제 사라지고, 누가 정리하는가"를 먼저 본다.
2. 정리는 사람이 기억하지 말고 소멸자(RAII)와 스마트 포인터에 맡긴다.
3. 프로그램이 정상 종료(rc 0)해도 정답은 아니다. 출력값까지 비교한다.

## 1. 메모리와 전달

- 값이 같아도 주소가 다르면 다른 객체다.
- 포인터 `p`는 대상의 주소, `&p`는 포인터 자신의 주소, `*p`는 대상 그 자체다.
- 지역 변수는 블록을 벗어나면 사라지고, `static` 지역 변수는 값이 남는다.
- 큰 데이터를 읽기만 할 때는 `const T&`로 받아 복사를 피한다.
- "값 없음"과 "0"은 다르다. 없을 수 있는 결과는 `std::optional`로 표현한다.

## 2. 누가 정리하는가

| 도구 | 소유 방식 |
| --- | --- |
| `unique_ptr` | 혼자 소유. 복사는 안 되고 `std::move`로 넘긴다 |
| `shared_ptr` | 여럿이 소유. 마지막 주인이 놓을 때 사라진다 |
| `weak_ptr` | 소유하지 않는다. 쓸 때만 `lock()` |

```cpp
auto a = std::make_shared<int>(7);
std::weak_ptr<int> watch = a;      // 주인 수는 그대로 1
auto b = a;                        // 주인 수 2
b.reset();                         // 1
a.reset();                         // 0, 여기서 사라짐
std::cout << watch.expired();      // 1
```

## 3. 다형성과 템플릿

- 부모 타입으로 불러도 `virtual` 함수는 실제 객체의 구현이 실행된다.
- 부모 포인터로 자식을 지운다면 부모 소멸자는 `virtual`이어야 한다.
- 타입만 다른 같은 코드는 템플릿으로 합친다.

```cpp
struct Sensor {
    virtual ~Sensor() = default;
    virtual std::string unit() const = 0;   // 몸통은 자식이 만든다
};
struct Lidar : Sensor {
    std::string unit() const override { return "m"; }
};
```

## 4. STL

| 상황 | 선택 |
| --- | --- |
| 순서대로 전부 남기기 (이력) | `vector` |
| 이름별 최신값 | `map` |
| 최솟값 찾기, 조건 개수 세기 | `min_element`, `count_if` |
| 여러 번 넣기 전에 칸 확보 | `reserve` (원소는 만들지 않음) |

`map[key]`는 없는 키를 새로 만든다. 조회만 할 때는 `find`를 쓴다.

```cpp
std::map<std::string, double> latest{{"battery", 11.8}};
bool missing = latest.find("yaw") == latest.end();   // true, 크기 1
latest["yaw"];                                       // 0.0이 생김, 크기 2
```

## 5. OT: AI 에이전트 시대의 개발자

AI가 코드를 완성해도 이해, 검증, 판단은 내 몫이다. 테스트 통과와 "왜 이렇게 만들었는지 설명할 수 있음"은 다른 이야기다.

## 다음에 확인할 것

- [ ] 오늘 실습 예제를 내 PC에서 직접 실행해 출력 비교하기
- [ ] 위 내용을 보지 않고 말로 설명해 보기
- [ ] 이번에 다루지 않은 ROS2 코드 읽기 이어서 보기

## 실습 풀이

[문제별 코드와 출력](12-14-cpp-exercises/README.md)
