# 2026-12-21 · ROS 2 커스텀 인터페이스와 rosidl (CH12)

## 오늘 배운 것 3줄

1. 표준 메시지로 부족하면 `.msg`, `.srv`, `.action`을 직접 만든다. 한 물체는 Obstacle 하나에, 한 장면은 Header + Obstacle 배열로 묶는다.
2. 파일을 CMake에 등록하고 빌드해야 rosidl이 Python 클래스와 C++ 헤더를 만든다. 파일만 만들면 타입은 생기지 않는다.
3. 타입이 맞아도 값은 틀릴 수 있고, 콜백이 없는 것과 빈 장면은 다르다.

## 1. 세 종류의 정의 파일

| 파일 | 구분선 `---` | 구획 | 예 |
| --- | --- | --- | --- |
| `.msg` | 0개 | 본문 | Obstacle, ObstacleArray |
| `.srv` | 1개 | 요청 / 응답 | SetGain |
| `.action` | 2개 | 목표 / 결과 / 피드백 | MoveTo |

```txt
# msg/Obstacle.msg
geometry_msgs/Point position
float32 radius       # m  (단위는 타입에 없으니 주석으로)
float32 confidence   # 0..1

# msg/ObstacleArray.msg
std_msgs/Header header       # 장면 공통: 시각(stamp), 좌표계(frame_id)
Obstacle[] obstacles         # [] 0개 이상, [3] 딱 3개, [<=10] 0~10개
int32 count

# action/MoveTo.action
geometry_msgs/Pose target    # 목표
---
bool success                 # 결과
---
float32 progress             # 피드백 (0..1)
```

- 파일 이름은 대문자로 시작(`ObstacleArray.msg`), 필드 이름은 소문자와 밑줄(`object_count`).
- 장면에 공통인 정보(센서 이름 등)는 Obstacle이 아니라 ObstacleArray에 둔다.
- 서버가 정한 값은 응답에, 진행 중 정보는 피드백에 둔다. 액션 구획 순서가 바뀌면 역할도 바뀐다.

## 2. 등록과 생성

외부 타입을 쓰면 세 곳을 고친다.

```xml
<!-- package.xml -->
<buildtool_depend>rosidl_default_generators</buildtool_depend>
<exec_depend>rosidl_default_runtime</exec_depend>
<depend>geometry_msgs</depend>
<member_of_group>rosidl_interface_packages</member_of_group>
```

```cmake
find_package(geometry_msgs REQUIRED)
rosidl_generate_interfaces(${PROJECT_NAME}
  "msg/Obstacle.msg"
  "msg/ObstacleArray.msg"
  DEPENDENCIES geometry_msgs std_msgs
)
```

`.msg` → (rosidl_adapter) `.idl` → (parser) → Python 생성기 / C++ 생성기가 각각 만든다. C++을 먼저 만들고 Python으로 번역하는 게 아니다.

| 실수 | 결과 |
| --- | --- |
| 파일만 만들고 CMake에 등록 안 함 | 빌드는 성공, 타입은 `not found` |
| 등록 이름 오타 | CMake 구성 오류 `doesn't exist` |
| 외부 타입 쓰고 DEPENDENCIES 누락 | `KeyError: 'sensor_msgs'` |
| 정의를 바꾼 뒤 한쪽 노드만 재시작 | 통신 불가 또는 예전 필드 |

## 3. 값 검사와 빈 장면

```python
from dataclasses import dataclass, field

@dataclass
class Obstacle:                      # 생성된 메시지 클래스를 흉내 낸 것
    x: float
    radius: float
    confidence: float

@dataclass
class ObstacleArray:
    obstacles: list = field(default_factory=list)
    count: int = 0

def valid(msg):                      # float32는 -0.35도 1.5도 담는다. 의미 검사는 코드가 한다
    if msg.count != len(msg.obstacles):
        return "COUNT"
    for o in msg.obstacles:
        if o.radius < 0:
            return "RADIUS"
        if not 0 <= o.confidence <= 1:
            return "CONFIDENCE"
    return "OK"

scene = [Obstacle(1.00, 0.2, 0.90), Obstacle(2.00, 0.3, 0.60), Obstacle(0.75, 0.1, 0.30)]
msg = ObstacleArray([o for o in scene if o.confidence >= 0.60])   # 경계값 0.60은 남는다
msg.count = len(msg.obstacles)                                   # 다 담은 뒤에 센다
print(valid(msg), msg.count)                                     # OK 2
print(valid(ObstacleArray([Obstacle(1, -0.35, 0.9)], 1)))        # RADIUS
print(valid(ObstacleArray([], 0)))                               # OK  빈 장면도 정상 메시지

def try_update(current, requested, limit=5.0):   # 세 계수를 전부 바꾸거나 하나도 안 바꾼다
    if all(0 <= v <= limit for v in requested):
        return True, requested
    return False, current

ok, gains = try_update((2.0, 1.0, 0.0), (4.0, 1.0, -1.0))
print(ok, gains)                                                 # False (2.0, 1.0, 0.0)  kp도 그대로

total = 4.0                                                      # 진행률 = 1 - 남은 거리 / 전체
print([1 - left / total for left in (3, 2, 1, 0)])               # [0.25, 0.5, 0.75, 1.0]
```

| 관찰 | 뜻 |
| --- | --- |
| 콜백 1회, 배열 길이 0 | 빈 장면을 받음 |
| 콜백 0회 | 물체 수를 알 수 없음 (침묵) |

침묵은 마지막 수신 시각과 Watchdog으로 잡는다. CH13의 deadline으로 이어진다.

## 다음에 확인할 것

- [ ] UE5 합성 데이터 라벨도 "장면 1건 = Header + 물체 배열" 구조로 설계해 보기
