# 2026-12-21 · ROS 2 기초와 Executor (CH09)

## 오늘 배운 것 3줄

1. ROS 2 노드는 Topic(계속 방송), Service(요청·응답), Action(긴 작업, 취소 가능), Parameter(설정)로 대화한다.
2. 콜백은 등록만 한다고 실행되지 않는다. `spin` 안의 Executor가 실행한다.
3. 스레드를 늘려도 같은 MutuallyExclusive 그룹이면 한 번에 하나만 돈다. 해결의 열쇠는 그룹이다.

## 1. 네 가지 통신 방식

| 방식 | 비유 | 언제 | Turtlesim 예 |
| --- | --- | --- | --- |
| Topic | 라디오 방송 | 계속 바뀌는 값 | `/turtle1/cmd_vel`, `/turtle1/pose` |
| Service | 주문하고 영수증 받기 | 짧게 끝나는 부탁 | `/spawn`, `/clear` |
| Action | 택배 주문(배송 조회, 취소) | 오래 걸리고 취소가 필요한 일 | `/turtle1/rotate_absolute` |
| Parameter | 설정 다이얼 | 노드가 가진 설정값 | `background_g` |

- 터미널마다 `source /opt/ros/jazzy/setup.bash`와 같은 `ROS_DOMAIN_ID`를 맞춘다. 다른 번호끼리는 안 보인다.
- `echo`, `hz`도 구독자다. 켜 두면 `topic info`의 구독자 수가 1 늘어난다.
- Service는 응답이 왔다고 성공이 아니다. 같은 이름으로 두 번 spawn하면 응답이 `name=''`으로 온다.

```bash
ros2 topic list -t                          # 이름 + 타입
ros2 topic info /turtle1/cmd_vel -v         # 발행자·구독자 수, QoS
ros2 topic hz /turtle1/pose                 # 초당 몇 번
ros2 service call /spawn turtlesim/srv/Spawn "{x: 1.0, y: 1.0, theta: 0.0, name: turtle2}"
ros2 param set /turtlesim background_g 150
ros2 action send_goal /turtle1/rotate_absolute turtlesim/action/RotateAbsolute "{theta: 1.57}" --feedback
```

## 2. 패키지와 Python 노드

만들고(`ros2 pkg create`) → 쓰고 → `setup.py`에 실행 이름 등록 → 작업 공간 루트에서 `colcon build` → `source install/local_setup.bash` → `ros2 run`.

```python
import rclpy
from rclpy.node import Node
from std_msgs.msg import String

class MinimalPublisher(Node):
    def __init__(self):
        super().__init__("minimal_publisher")
        self.pub = self.create_publisher(String, "topic", 10)        # 타입, 이름, depth
        self.i = 0
        self.timer = self.create_timer(0.5, self.timer_callback)     # 예약만 한다. 괄호 없이 넘긴다

    def timer_callback(self):
        msg = String()
        msg.data = f"Hello World: {self.i}"
        self.pub.publish(msg)
        self.i += 1

def main():
    rclpy.init()
    node = MinimalPublisher()
    rclpy.spin(node)        # 여기서 Executor가 콜백을 실행한다
```

- 타이머 0.5초 = 1 ÷ 0.5 = 2 Hz. 실측 1.999 Hz.
- 서비스 클라이언트의 두 기다림은 다르다. `wait_for_service` 실패 = 요청을 보내지도 않음, `spin_until_future_complete` 시간 초과 = 보냈는데 답이 없음.

## 3. Executor와 동시성

80ms 걸리는 인지 콜백과 20ms 제어 타이머가 일꾼 1명(Single)을 나눠 쓰면, 제어 기회가 80 ÷ 20 = 약 4번 밀린다.

| 조건 (scan 0.5초, 제어 50ms 목표) | 최대 제어 간격 |
| --- | --- |
| Single | 530 ms |
| Multi, 기본 그룹 그대로 | 520 ms (그대로 느림) |
| Multi, scan을 다른 그룹으로 분리 | 65 ms |

```python
from rclpy.callback_groups import MutuallyExclusiveCallbackGroup
from rclpy.executors import MultiThreadedExecutor

self.scan_group = MutuallyExclusiveCallbackGroup()            # 제어와 다른 그룹
self.sub = self.create_subscription(LaserScan, "/scan", self.scan, 10,
                                    callback_group=self.scan_group)
executor = MultiThreadedExecutor(num_threads=4)
```

동시에 돌게 되면 공유 값이 깨질 수 있다. (0, 0)에 두 작업이 +1, +10을 하면 정답은 (2, 20)인데, 둘 다 (0, 0)을 읽고 쓰면 (1, 10)이 된다.

```python
import threading

def run(use_lock):
    state = [(0, 0)]
    lock, both_read = threading.Lock(), threading.Barrier(2)

    def update():
        if use_lock:
            with lock:                       # 읽기-계산-쓰기를 통째로 잠근다
                x, y = state[0]
                state[0] = (x + 1, y + 10)
        else:
            x, y = state[0]
            both_read.wait()                 # 두 작업이 같은 옛 값을 읽게 만든다
            state[0] = (x + 1, y + 10)

    workers = [threading.Thread(target=update) for _ in range(2)]
    for w in workers:
        w.start()
    for w in workers:
        w.join()
    return state[0]

print("race:", run(False))   # race: (1, 10)  갱신 하나 손실
print("lock:", run(True))    # lock: (2, 20)
```

- `spin_once(timeout_sec=0.01)`의 timeout은 "기다릴 시간"이지 콜백 실행 시간 제한이 아니다.
- 콜백 안에서 서비스 응답을 기다리면 응답 콜백이 실행되지 못해 멈춘다. 요청 후 바로 반환하고 `add_done_callback`으로 받는다.

## 다음에 확인할 것

- [ ] 학원 PC에서 Multi 기본 그룹과 분리 그룹의 제어 간격 직접 재 보기
- [ ] UE5 시뮬레이터를 ROS 2와 연결한다면 센서 콜백과 제어 콜백을 다른 그룹에 두기
