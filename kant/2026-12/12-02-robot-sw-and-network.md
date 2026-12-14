# 2026-12-02 · 로봇 SW 스택과 실시간성, 로봇 통신, OSI 7계층

## 오늘 배운 것 3줄

1. 로봇 SW는 층마다 도는 속도가 다르고(멀티레이트), 시간은 주기·지연·지터로 나눠 본다.
2. 상태는 로봇 → 클라우드로, 명령은 클라우드 → 로봇으로 오가며, 로봇 안 명령도 그냥 믿으면 안 된다.
3. 데이터는 층을 내려가며 헤더가 붙고(캡슐화), 받는 쪽은 역순으로 푼다.

## 1. 로봇 소프트웨어와 실시간성

| 층 | 1초 동안 (예시) | 대표 기술 |
| --- | --- | --- |
| 제어 | 1000회 | PID |
| 인지 | 30회 | SLAM, 센서 융합 |
| 지역 계획 | 10회 | DWA |
| 전역 계획 | 1회 | A*, Dijkstra |

- **주기**: 얼마나 자주 / **지연**: 입력에서 출력까지 / **지터**: 간격이 흔들리는 정도
- 디지털 제어는 Δt가 일정하다고 가정한다. 지터가 생기면 적분·미분이 틀어져 진동한다.
- **Hard**(늦으면 실패, 에어백) / **Firm**(늦으면 버림, 영상 프레임) / **Soft**(늦어도 쓸모, 대시보드)
- Hard 작업은 MCU에 둔다. 리눅스 지터는 PREEMPT_RT와 "루프 안 동적 할당·파일 I/O·블로킹 금지"로 줄인다.
- 마감은 평균이 아니라 최악의 실행 시간(WCET)으로 따진다.

```python
# Rate Monotonic: CPU 사용률이 이 값 이하면 모든 마감 보장
for n in [1, 2, 3, 100]:
    print(n, f"{n * (2 ** (1 / n) - 1):.1%}")    # 100%, 82.8%, 78.0%, 69.6%

# 지터가 미분을 틀리게 하는 예: 오차 10 → 8, 코드는 Δt=1ms라고 믿는다
change = 8 - 10
print(change / 1.0, change / 0.5)               # -2.0 (믿는 값), -4.0 (실제 0.5ms였다면)
```

## 2. 로봇 통신: 상태와 명령이 오가는 길

- 로봇 안: UART(1:1), CAN(공통 선, 모두 듣기), Ethernet(주소 적은 묶음)
- 로봇 안 프로그램끼리: ROS 2 (Publisher → Topic → Subscriber)
- 클라우드 접속 7단계: SSID → WPA2/3 → DHCP → DNS → TCP·TLS → 장치 인증 → MQTT
- MQTT 토픽 예: 상태 `robots/robot-01/status`, 명령 `robots/robot-01/command`
- 명령은 "받음 ≠ 도착". 접수 · 실행 · 완료를 따로 보고한다.
- TLS는 로봇 밖만 지킨다. 로봇 안 명령에는 HMAC·순번·유효기한을 붙여 검사한다.

```python
import hashlib, hmac, struct

key = b"demo-key-only-for-study"
session = bytes(16)
body = struct.pack(">BBHH16sIIh", 1, 1, 1, 7, session, 42, 10200, 300)
tag = hmac.new(key, b"ROBOT-CMD-v1\x00" + body, hashlib.sha256).digest()
packet = body + tag
print(len(body), len(tag), len(packet))          # 32 32 64 (CAN FD 한 프레임)

def accept(packet, now, last_seq):
    body, tag = packet[:32], packet[32:]
    expect = hmac.new(key, b"ROBOT-CMD-v1\x00" + body, hashlib.sha256).digest()
    _, _, sender, target, _, seq, expiry, speed = struct.unpack(">BBHH16sIIh", body)
    return (hmac.compare_digest(tag, expect)      # 1 검증값
            and sender == 1 and target == 7      # 2 장치 번호
            and seq > last_seq                   # 3 순번 (옛 명령 재전송 차단)
            and now <= expiry                    # 4 유효기한
            and abs(speed) <= 500)               # 5 허용 범위

print(accept(packet, now=10000, last_seq=41))    # True
print(accept(packet, now=10000, last_seq=42))    # False: 같은 순번 재전송
print(accept(packet, now=10201, last_seq=41))    # False: 기한 지남
```

HMAC은 위조·변경을 잡지만 내용을 숨기지는 않는다. 숨기려면 암호화가 따로 필요하다.

## 3. OSI 7계층

로그인 요청 하나가 층을 내려가며 커진다.

```python
http = 161                    # 요청 줄·헤더 106B + JSON 본문 55B
tls = 5 + http + 1 + 16       # 헤더 + 데이터 + 내부 유형 + 인증 태그
tcp = tls + 20
ip = tcp + 20
eth = ip + 14 + 4             # Ethernet 헤더 + FCS
print(http, tls, tcp, ip, eth)                   # 161 183 203 223 241

seq = 5001
print("ACK =", seq + tls)                        # 5184: 다음에 받을 바이트 번호
```

| 주소 | 역할 | 구간을 지나면 |
| --- | --- | --- |
| IP | 최종 목적지 | 그대로 |
| 포트 | 받을 프로그램 (HTTPS 443) | 그대로 |
| MAC | 이번 구간의 다음 상대 | 바뀜 |

| OSI 7계층 | TCP/IP 4계층 | 오늘의 예 |
| --- | --- | --- |
| 7 응용 · 6 표현 · 5 세션 | 응용 | HTTP |
| 4 전송 | 전송 | TCP |
| 3 네트워크 | 인터넷 | IPv4 |
| 2 데이터 링크 · 1 물리 | 링크 | Ethernet, 신호 |

"페이지 없음"이나 "비밀번호 틀림" 응답이 왔다면 통신은 성공한 것이다. 문제는 응용 계층에 있다.

## 다음에 확인할 것

- [ ] 터틀봇의 Raspberry Pi와 OpenCR이 실제로 어떤 방식(UART/USB)으로 연결되는지
- [ ] Wireshark로 내 로그인 요청의 캡슐화를 직접 보기
