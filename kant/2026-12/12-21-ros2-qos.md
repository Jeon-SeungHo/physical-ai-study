# 2026-12-21 · ROS 2 QoS 정책과 DDS (CH13)

## 오늘 배운 것 3줄

1. 카메라는 몇 프레임 놓쳐도 되고 비상 정지는 한 번도 놓치면 안 된다. 그래서 토픽마다 QoS를 따로 정한다.
2. 연결은 "같음"이 아니라 "구독자 요구 ≤ 발행자 제안"이다. 막히는 조합은 Best-Effort→Reliable, Volatile→Transient Local 둘뿐이다.
3. 토픽과 타입이 맞는데 0건이면 QoS를 의심하고, 침묵은 Deadline으로 잡는다.

## 1. 세 가지 정책

| 정책 | 질문 | 선택지 |
| --- | --- | --- |
| Reliability | 잃으면 다시 보낼까 | Reliable(재전송) / Best-Effort(버리고 최신) |
| Durability | 늦게 온 구독자에게 예전 것을 줄까 | Volatile(안 줌) / Transient Local(마지막 것 줌) |
| History + depth | 큐가 차면 무엇을 버릴까 | KeepLast(N) / KeepAll |

| 프로파일 | depth | Reliability | Durability | 용도 |
| --- | --- | --- | --- | --- |
| Default (숫자 `10`만 준 경우) | 10 | Reliable | Volatile | 명령 |
| Sensor Data | 5 | Best-Effort | Volatile | 카메라, LiDAR |
| 지도용 (직접 조합) | 1 | Reliable | Transient Local | `/map`, `/tf_static` |

```python
from rclpy.qos import QoSProfile, ReliabilityPolicy, DurabilityPolicy, qos_profile_sensor_data

self.sub = self.create_subscription(LaserScan, "/scan", self.on_scan, qos_profile_sensor_data)
latched = QoSProfile(depth=1,
                     reliability=ReliabilityPolicy.RELIABLE,
                     durability=DurabilityPolicy.TRANSIENT_LOCAL)
self.pub = self.create_publisher(OccupancyGrid, "/map", latched)
```

ROS 2는 DDS가 중앙 마스터 없이 노드끼리 서로를 찾는다(분산 디스커버리). 그래서 ROS 1의 roscore 같은 단일 장애점이 없다.

## 2. 호환성, 늦은 접속, 큐, 침묵

```python
from collections import deque

LEVEL = {"best_effort": 0, "reliable": 1, "volatile": 0, "transient_local": 1}

def compatible(pub, sub):                    # (reliability, durability)
    if LEVEL[sub[0]] > LEVEL[pub[0]]:
        return "연결 안 됨 (RELIABILITY)"
    if LEVEL[sub[1]] > LEVEL[pub[1]]:
        return "연결 안 됨 (DURABILITY)"
    return "연결"

print(compatible(("best_effort", "volatile"), ("reliable", "volatile")))      # 센서 + 기본값 구독 → 안 됨
print(compatible(("reliable", "volatile"), ("best_effort", "volatile")))      # 연결
print(compatible(("reliable", "volatile"), ("reliable", "transient_local")))  # 안 됨 (DURABILITY)

def late_join_gets_old(pub_durability, sub_durability):   # 연결됨 ≠ 이전 메시지를 받음
    return pub_durability == sub_durability == "transient_local"
print(late_join_gets_old("transient_local", "volatile"))  # False  연결은 되지만 못 받음

queue = deque(maxlen=2)                      # KeepLast depth 2
for n in range(1, 6):
    queue.append(n)
print(list(queue))                           # [4, 5]  오래된 1, 2, 3이 버려짐

def deadline_missed(last_rx, now, deadline=0.5):
    return now - last_rx > deadline
print(deadline_missed(0.0, 0.4), deadline_missed(0.0, 0.6))   # False True
```

| 실험 | 결과 |
| --- | --- |
| Best-Effort 발행 + Reliable 구독 | `INCOMPATIBLE_QOS`, received=0 (발행 로그는 계속 늘어남) |
| 발행 3초 뒤 Volatile 구독 / TL 구독 | 0건 / 1건 |
| TL 구독을 발행자 종료 후 실행 | 0건 (보관은 발행자가 한다) |
| heartbeat 0.2초, 3초 뒤 정지, deadline 0.5초 | 정지 후 약 0.5초마다 `DEADLINE_MISSED` |
| deadline을 주기보다 짧게 (0.1초) | 정상 발행 중에도 계속 위반 |

## 3. 안 받아질 때

1. 토픽이 목록에 있나 (노드 실행, `ROS_DOMAIN_ID`)
2. 타입이 같은가
3. `ros2 topic info <토픽> --verbose`로 양쪽 Reliability, Durability 대조

| 토픽 | Reliability | Durability | 근거 |
| --- | --- | --- | --- |
| /scan, /image | Best-Effort | Volatile | 최신성 우선, 유실 허용 |
| /cmd_vel | Reliable | Volatile | 명령은 놓치면 안 됨 |
| /map | Reliable | Transient Local, depth 1 | 늦게 온 노드도 받아야 함 |

## 다음에 확인할 것

- [ ] 터틀봇 /scan을 기본값(`10`)으로 구독해 0건이 나오는지 직접 재현
