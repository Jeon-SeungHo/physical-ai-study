# 2026-12-14 · C++ 실습 풀이

파일 하나가 문제 하나입니다. 각 파일은 단독으로 빌드됩니다.

```bash
g++ -std=c++17 -Wall -Wextra -Wpedantic 01_pointer.cpp -o run && ./run
```

| 파일 | 핵심 풀이 | 출력 |
| --- | --- | --- |
| [01_pointer](01_pointer.cpp) | `*p = 20;` | `20,10` |
| [02_static](02_static.cpp) | `static` 값은 호출 사이에 남음 | `1,1` / `1,2` |
| [03_const_ref](03_const_ref.cpp) | `const T&`로 받아 복사 없애기 | 복사 1번 → 0번 |
| [04_optional](04_optional.cpp) | null 확인 후 `std::nullopt` | `42` / `ABSENT` |
| [05_raii](05_raii.cpp) | 소멸자에서 해제 | 조기 return에도 `release` |
| [06_unique_ptr](06_unique_ptr.cpp) | `make_unique`, `reset()` | `create` `7` `destroy` `1` |
| [07_shared_ptr](07_shared_ptr.cpp) | 복사로 공동 소유 | 주인 수 2 → 1 → 0 |
| [08_polymorphism](08_polymorphism.cpp) | `override` 구현 후 등록 | `4` / `1` |
| [09_template_clamp](09_template_clamp.cpp) | 함수 템플릿 | `1` / `255` |
| [10_stl_algorithm](10_stl_algorithm.cpp) | `min_element`, `count_if` | `0.4,2` |
| [11_map_latest](11_map_latest.cpp) | 갱신은 `[]`, 조회는 `find` | `11.8,0,2` |
