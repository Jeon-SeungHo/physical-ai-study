# 2026-12-07 · Python으로 모터와 로봇 다루기

## 오늘 배운 것 3줄

1. 모터는 방향 핀(IN1·IN2)과 PWM(duty, 켜진 시간 비율)으로 움직이고, 실제 결과는 encoder로 잰다.
2. 바퀴 두 개 로봇은 좌우 속도의 평균으로 앞으로 가고, 차이로 돈다(차동 구동).
3. 함수 → 모듈 → 클래스로 코드를 정리하고, 센서마다 같은 `read()` 꼴을 두면 한 반복문으로 읽을 수 있다.

## 1. 실행 환경

- 프로젝트마다 가상환경(`.venv`)을 만든다. 시스템 Python은 건드리지 않는다.
- 노트북 코드를 실행하는 것은 커널이다. 커널은 마지막으로 실행한 셀의 값을 기억한다.
- `pip freeze > requirements.txt`로 환경을 기록해 두면 다른 PC에서 다시 만들 수 있다.

## 2. 모터와 encoder

- duty 40%는 "속도 40%"가 아니라 "켜진 시간 40%"다. 실제로는 약 22.1rpm으로 돌았다.
- encoder는 1회전에 4,096 tick. 누적값이라 "나중 − 처음"으로 변화량을 본다.
- 정지 명령을 내려도 관성 때문에 바퀴는 조금 더 돈다. 멈춘 것은 RPM으로 확인한다.

```python
def rpm(ticks_before, ticks_after, t0, t1, ticks_per_rev=4096):
    return (ticks_after - ticks_before) / ticks_per_rev * 60 / (t1 - t0)

print(f"{rpm(4000, 4136, 1.0, 1.1):.2f} rpm")       # 19.92 rpm

period_ms = 1000 / 1000                             # PWM 1,000Hz → 주기 1ms
print(f"duty 40% → HIGH {period_ms * 0.4:.1f} ms")  # 0.4 ms
```

## 3. 차동 구동

```python
import math

def body_velocity(left, right, wheel_separation=0.160):
    linear = (left + right) / 2                                       # m/s
    yaw_rate = math.degrees((right - left) / wheel_separation)        # °/s
    return linear, yaw_rate

print(body_velocity(0.10, 0.10))     # (0.1, 0.0)    직진
print(body_velocity(-0.08, 0.08))    # (0.0, 57.29…) 제자리 좌회전
print(body_velocity(0.04, 0.12))     # (0.08, 28.6…) 왼쪽 곡선

def angle_delta(current, previous):  # 179° → -179°는 358°가 아니라 2°
    return (current - previous + 180) % 360 - 180
print(angle_delta(-179, 179))        # 2
```

## 4. 함수와 모듈에서 조심할 것

```python
import math
from copy import deepcopy

print(0.1 + 0.2 == 0.3, math.isclose(0.1 + 0.2, 0.3))   # False True  실수는 isclose로

def bad_add(value, log=[]):          # 기본값 리스트는 한 번만 만들어진다
    log.append(value)
    return log
print(bad_add(1.0), bad_add(2.0))    # [1.0, 2.0] [1.0, 2.0]  기록이 섞임

def good_add(value, log=None):
    if log is None:
        log = []
    log.append(value)
    return log
print(good_add(1.0), good_add(2.0))  # [1.0] [2.0]

original = [[0.8, 0.9]]
shallow, deep = original.copy(), deepcopy(original)
shallow[0].append(1.0)
print(original, deep)                # [[0.8, 0.9, 1.0]] [[0.8, 0.9]]  얕은 복사는 안쪽을 공유
```

- `print`는 보여주기, `return`은 돌려주기. 계산 결과를 이어 쓰려면 `return`.
- 고친 `.py` 모듈은 `importlib.reload`로 다시 읽어야 노트북에 반영된다.

## 5. 센서 데이터와 클래스

| 자료구조 | 언제 |
| --- | --- |
| list | 순서 있는 기록 (거리 로그, LiDAR 360개) |
| tuple | 바뀌지 않는 묶음 (x, y, yaw) |
| dict | 이름으로 찾기 (센서 이름 → 값) |
| set | 있나 없나, 중복 제거 (본 표식 ID) |

- LiDAR 값의 `inf`(못 찾음), `nan`(오류), 음수는 걸러낸다.
- 포함 검사는 list가 O(n), set이 평균 O(1). 실습에서 약 5만 배 차이가 났다.
- 상속은 "~의 한 종류", 합성은 "~를 가진다". 로봇 제어기는 모터와 센서를 가지므로 합성.
- 정지 코드는 `finally`에 둔다. 오류가 나도 반드시 실행된다.

```python
import math
from dataclasses import dataclass, field

class Sensor:
    def __init__(self, name):
        self.name = name
    def read(self):
        raise NotImplementedError

class Lidar(Sensor):
    def read(self):
        raw = [0.8, float("inf"), float("nan"), -0.1, 0.5]
        return [d for d in raw if math.isfinite(d) and d > 0]

class Imu(Sensor):
    def read(self):
        return {"yaw": 15.0, "gyro_z": 0.0}

for s in [Lidar("front"), Imu("body")]:      # 센서가 늘어도 이 반복문은 그대로
    print(s.name, s.read())                 # front [0.8, 0.5] / body {...}

def drive(speed):
    try:
        if not -0.22 <= speed <= 0.22:
            raise ValueError(f"속도 범위 밖: {speed}")
        print("주행", speed)
    except ValueError as error:
        print("거부:", error)
    finally:
        print("정지")                         # 성공이든 실패든 항상 실행

drive(0.1)
drive(0.3)

@dataclass
class RobotState:
    x: float
    y: float
    yaw: float
    notes: list = field(default_factory=list)   # 객체마다 새 리스트

a, b = RobotState(0.5, 1.0, 0.0), RobotState(0.5, 1.0, 0.0)
print(a == b, a is b)                           # True False  (== 값 비교, is 같은 객체인지)
```

## 다음에 확인할 것

- [ ] 실제 터틀봇에서 "명령 속도 ≠ 실제 속도"를 odometry로 직접 비교
