# 2026-12-21 · ROS 2 토픽 입문: 서빙 로봇 속도 메시지 (CH10)

## 오늘 배운 것 3줄

1. 발행자 A가 20 Hz로 Twist(0.2 m/s, 0.1 rad/s)를 보내면 구독자 B와 C는 나눠 받지 않고 각자 전부 받는다.
2. 통신하려면 토픽 이름, 메시지 타입, QoS, 도메인이 모두 맞아야 한다. 발행 로그만 보고 성공이라 판단하지 않는다.
3. 콜백이 느릴 때 depth를 키우면 더 많이 처리하지만 더 오래된 값을 읽는다.

## 1. 속도 메시지와 발행 빈도

| 항목 | 값 |
| --- | --- |
| 토픽 | `/ch10/lesson/cmd_vel` |
| 타입 | `geometry_msgs/msg/Twist` |
| 값 | linear.x = 0.2 m/s, angular.z = 0.1 rad/s (약 5.7°/s) |
| 주기 | 0.05초 → 1 ÷ 0.05 = 20 Hz |

발행 빈도(20 Hz)와 메시지 안의 값(0.2 m/s)은 별개다. 주기를 0.1초로 바꾸면 10 Hz가 되지만 속도 값은 그대로다.

| 패키지 | 예 |
| --- | --- |
| std_msgs | String, Bool, Int64 |
| geometry_msgs | Twist, Pose |
| sensor_msgs | LaserScan, Image, Imu |
| nav_msgs | Odometry, Path |

```python
def tick(self):                       # create_timer(0.05, self.tick)로 등록
    msg = Twist()
    msg.linear.x = 0.2
    msg.angular.z = 0.1
    self.pub.publish(msg)             # publish가 끝나도 구독자가 처리했다는 뜻은 아니다
```

C++도 구조는 같다: `class A : public rclcpp::Node`, `create_publisher<Twist>(...)`, `create_wall_timer(50ms, [this]{ tick(); })`, `rclcpp::spin(node)`. 같은 토픽·타입이면 C++ 발행자와 Python 구독자가 통신된다.

## 2. 안 받아질 때 진단 순서

1. `ros2 node list`: 노드가 보이나
2. `ros2 topic list -t`: 이름과 타입, 비슷한 철자가 있나
3. `ros2 topic info <토픽> -v`: 발행자·구독자 수, QoS
4. `ros2 topic echo`: 관찰자는 받나

| 구간 | 발행 이름 끝 | B 누계 | 구간 증가 |
| --- | --- | --- | --- |
| 정상 | cmd_vel | 20 | 20 |
| 이름 오류 | cmd_velocity | 20 | 0 (발행 로그는 20건 찍힘) |
| 복구 | cmd_vel | 40 | 20 |

누계가 아니라 같은 시간 구간의 증가량을 비교한다.

## 3. 느린 콜백과 대기열 깊이

발행 50 ms, 콜백 300 ms면 한 건 처리하는 동안 300 ÷ 50 = 6건이 도착하고, 초당 1 ÷ 0.3 ≈ 3.3건만 처리한다. KEEP_LAST는 깊이만큼 최근 것만 남기고 오래된 것부터 버린다.

```python
from collections import deque

def simulate(depth, publish_ms=50, callback_ms=300, count=200):
    queue, handled, ages, busy_until, last = deque(maxlen=depth), [], [], 0, count * publish_ms
    for t in range(0, last + callback_ms * (depth + 1), publish_ms):   # 남은 대기열까지 처리
        n = t // publish_ms + 1
        if n <= count:
            queue.append((n, t))              # 가득 차면 가장 오래된 것이 밀려난다
        if t >= busy_until and queue:
            seq, sent = queue.popleft()
            handled.append(seq)
            ages.append(t - sent)
            busy_until = t + callback_ms
    return len(handled), handled[:5], sum(ages) / len(ages)

for depth in (1, 10):
    n, first, age = simulate(depth)
    print(f"depth {depth:2}: 처리 {n}건, 처음 번호 {first}, 평균 나이 {age:.0f} ms")
# depth  1: 처리 35건, 처음 번호 [1, 7, 13, 19, 25] → 항상 최신, 나이 짧음
# depth 10: 처리 44건, 처음 번호 [1, 2, 4, 10, 16] → 더 많이 처리, 나이 김
```

| 깊이 | 강의 실측 처리 | 처리 시작 때 메시지 나이 |
| --- | --- | --- |
| 1 | 35건 | 약 14 ms |
| 10 | 44건 | 약 469 ms |

속도 명령처럼 최신값이 중요하면 작은 깊이, 빠짐없이 처리해야 하면 큰 깊이를 쓴다.

## 다음에 확인할 것

- [ ] 실제 로봇 cmd_vel은 TwistStamped(시각 헤더 포함)인지 터틀봇에서 확인
