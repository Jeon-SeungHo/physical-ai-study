# 2026-12-08 · 물류창고 임무(BFS·JSON)와 NumPy 기초

## 오늘 배운 것 3줄

1. 경로 계획(BFS)과 실제 이동을 나누고, 경로가 없으면 아예 출발하지 않는다.
2. NumPy는 반복문 없이 배열 전체에 한 번에 계산한다(벡터화).
3. 배열은 항상 모양(shape)·자료형(dtype)·방향(axis)을 확인한다. 틀려도 오류 없이 틀린 답이 나온다.

## 1. 물류창고 임무

- 목표 선반과 좌표는 코드에 적지 말고 입력(task)에서 꺼낸다. 다른 세계에서도 동작해야 한다.
- 검사 조건은 네 개 모두: ID 일치 + 선반 표식 + 거리 0.50~0.80m + |bearing| ≤ 15°.
- 이미 검사한 ID는 set에 넣어 중복 처리를 막고, `logging`으로 중요도가 붙은 기록을 남긴다.
- 끝내기 전 Restart & Run All. 처음부터 다시 돌려도 같은 결과가 나와야 완료다.

```python
import json
import tempfile
from collections import deque
from pathlib import Path

def plan_path(graph, start, goal, blocked):
    queue, visited = deque([[start]]), {start}    # 먼저 넣은 것을 먼저 꺼낸다
    while queue:
        path = queue.popleft()
        if path[-1] == goal:
            return path
        for nxt in graph[path[-1]]:
            edge = tuple(sorted((path[-1], nxt)))
            if nxt not in visited and edge not in blocked:
                visited.add(nxt)
                queue.append(path + [nxt])
    return None                                   # 경로 없음 → 출발하지 않는다

graph = {"A": ["B", "C"], "B": ["A", "D"], "C": ["A", "D"], "D": ["B", "C"]}
assert plan_path(graph, "A", "D", {("A", "B")}) == ["A", "C", "D"]
assert plan_path(graph, "A", "A", set()) == ["A"]
print(plan_path(graph, "A", "D", {("A", "B"), ("A", "C")}))   # None

result = Path(tempfile.mkdtemp()) / "inventory.json"
with result.open("w", encoding="utf-8") as f:
    json.dump({"inspected": ["R04-2"], "status": "완료"}, f, ensure_ascii=False)
with result.open("r", encoding="utf-8") as f:
    print(json.load(f))                           # {'inspected': ['R04-2'], 'status': '완료'}
```

## 2. NumPy: 배열 연산

```python
import numpy as np

print([60, 90] * 2)                       # [60, 90, 60, 90]  list는 이어 붙이기
print(np.array([60, 90]) * 2)             # [120 180]         배열은 값마다 곱하기

cm = np.array([60, 60, 60, 120])
seconds = cm * 0.01 / 0.15                # 단위 맞추고 속도로 나누기
print(seconds, seconds.sum())             # [4. 4. 4. 8.] 20.0

print(np.arange(0, 360, 90))              # [  0  90 180 270]  간격으로, 끝 제외
print(np.linspace(0, 0.2, 5))             # [0. 0.05 0.1 0.15 0.2]  개수로, 끝 포함
```

## 3. NumPy: 배열의 구조

| 로봇 데이터 | shape |
| --- | --- |
| LiDAR 거리 | (360,) |
| 위치 기록 100번 | (100, 2) |
| RGB 이미지 | (120, 160, 3) |

```python
import numpy as np

raw = np.array([[120, 130, 140, 150],     # 검사대 A
                [220, 240, 250, 230],     # 검사대 B
                [180, 190, 200, 210]],    # 검사대 C
               dtype=np.uint8)            # uint8은 0~255만 담는다

wrong = raw + 30                          # 240 + 30 = 270 → 넘쳐서 14
print(wrong[1])                           # [250  14  24   4]

right = np.clip(raw.astype(np.int16) + 30, 0, 255)   # 넓히기 → 더하기 → 자르기
row_mean = right.mean(axis=1)             # 한 행 = 검사대 하나 → 검사대별 평균
print(row_mean)                           # [165.   253.75 225.  ]
print("ABC"[int(np.argmax(row_mean))])    # B
print("ABC"[int(np.argmax(wrong.mean(axis=1)))])   # C  ← 오버플로 때문에 틀린 선택

print(np.arange(6).reshape(3, 2).shape)   # (3, 2)  값 개수가 같을 때만 모양 변경
```

- `axis=0`은 열마다(세로로 접기), `axis=1`은 행마다(가로로 접기). 접은 축이 shape에서 사라진다.
- `min`/`max`는 값, `argmin`/`argmax`는 위치. 그 번호로 다른 배열에서 이름·좌표를 꺼낸다.

## 다음에 확인할 것

- [ ] UE5 합성 이미지 밝기 증강도 astype → 연산 → clip 순서로 하기
