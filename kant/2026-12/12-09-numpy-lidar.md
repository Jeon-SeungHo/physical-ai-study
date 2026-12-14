# 2026-12-09 · NumPy로 LiDAR 다루기: 선택, 조건, 좌표

## 오늘 배운 것 3줄

1. 슬라이싱으로 방향을 자르고(끝은 제외), 조건으로 True/False 표(마스크)를 만들어 쓸 수 있는 값만 고른다.
2. 골라낸 뒤의 번호는 밀리므로, 원래 칸 번호(= 방향)를 따로 챙긴다.
3. 브로드캐스팅으로 여러 점의 거리를 한 줄에 구하고, (거리, 각도)를 (x, y)로 바꿔 전방 위험을 판단한다.

## 1. 선택: 인덱싱, 슬라이싱, 뷰

수업 LiDAR는 칸 번호 = 각도다. 0 정면, 90 왼쪽, 180 뒤, 270 오른쪽.

```python
import numpy as np

scan = np.linspace(1.0, 3.0, 360)
left = scan[60:121]                               # 60~120°, 끝(121)은 빠짐 → 61칸
front = np.concatenate((scan[330:], scan[:31]))   # 정면 ±30°는 배열 끝과 앞에 나뉨
print(left.size, front.size)                      # 61 61

a = np.array([2, 3, 4, 5, 6, 7])
view = a[1:4]
view[0] = 9
print(a)                                          # [2 9 4 5 6 7]  슬라이싱은 원본과 연결(뷰)
safe = a[1:4].copy()
safe[0] = 0
print(a)                                          # [2 9 4 5 6 7]  copy는 독립
```

길이 좁은지는 평균이 아니라 최솟값으로 본다. 기둥 하나가 평균에 묻힐 수 있다.

## 2. 조건: 마스크와 원래 번호

```python
import numpy as np

scan = np.array([0.8, np.nan, 0.3, np.inf, 0.05, 1.2])
valid = np.isfinite(scan) & (scan >= 0.12) & (scan <= 3.5)   # 배열 조건은 & | ~, 각각 괄호
print(valid)                                  # [ True False  True False False  True]
print(valid.sum(), valid.mean())              # 3 0.5  (개수, 비율)

ids = np.where(valid)[0]                      # [0 2 5]  원래 칸 번호
k = np.argmin(scan[ids])                      # 1        골라낸 뒤의 위치
print(ids[k])                                 # 2        원래 번호 = 방향

angles = np.arange(360)
front = (angles <= 30) | (angles >= 330)      # 30 이하 "또는" 330 이상
print(front[345], front[90])                  # True False
```

## 3. 좌표: 브로드캐스팅, 거리, 회전

```python
import numpy as np

items = np.array([[3., 2.], [5., 1.], [4., 7.]])   # (3, 2)
robot = np.array([1., 1.])                         # (2,)  오른쪽 끝 shape가 맞으면 계산된다
distances = np.sqrt(((items - robot) ** 2).sum(axis=1))
print(np.round(distances, 2), np.argmin(distances))   # [2.24 4.   6.71] 0

R = np.array([[0, -1], [1, 0]])                    # 반시계 90°: (x, y) → (-y, x)
local = np.array([[0, 2], [2, 0]])
print(local @ R.T + np.array([6, 4]))              # [[4 4] [6 6]]  돌리고 → 옮기기

remaining = np.array([False, True, True])          # 이미 처리한 것은 inf로 빼고 고르기
print(np.argmin(np.where(remaining, distances, np.inf)))   # 1
```

`*`는 같은 칸끼리, `@`는 행렬곱이다. 점을 한 행씩 쌓은 배열은 `points @ R.T`로 돌린다.

## 4. LiDAR 한 번을 판단으로 바꾸기

```python
import numpy as np

def analyze(scan, risk_m=1.5):
    angles = np.arange(scan.size)
    valid = np.isfinite(scan) & (scan >= 0.12) & (scan <= 3.5)
    front = (angles <= 30) | (angles >= 330)
    nearest = int(np.argmin(np.where(valid, scan, np.inf)))   # 무효 칸은 inf로 덮어 번호 유지
    theta = np.deg2rad(angles[valid])                          # 거리와 각도에 같은 마스크
    points = np.column_stack((scan[valid] * np.cos(theta), scan[valid] * np.sin(theta)))
    danger = valid & front & (scan <= risk_m)
    return nearest, points.shape, bool(danger.any())

scan = np.full(360, 3.0)
scan[90] = 0.6          # 왼쪽 옆 0.6m: 가장 가깝지만 위험은 아니다
print(analyze(scan))    # (90, (360, 2), False)
scan[15] = 1.2          # 정면 오른쪽 앞 1.2m
print(analyze(scan))    # (90, (360, 2), True)  → 정지
```

"가장 가까운 장애물"과 "전방 위험"은 다른 질문이다.

## 다음에 확인할 것

- [ ] 실제 ROS LaserScan은 칸 번호 ≠ 각도일 수 있다. `angle_min`, `angle_increment`로 각도 배열 만들기
- [ ] UE5 가상 LiDAR는 단위(cm)와 축 방향을 내보낼 때 한 곳에서 변환하기
