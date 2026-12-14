# 2026-12-03 · 리눅스 기초와 컴퓨터 구조

## 오늘 배운 것 3줄

1. 터미널은 입출력 창이고 명령을 해석하는 것은 셸(Bash)이다. 명령은 `명령어 + 옵션 + 인자`.
2. 권한은 필요한 만큼만(`chmod u+x`), 프로세스는 SIGTERM으로 정리하고 SIGKILL은 마지막 수단.
3. 프로그램이 돌려면 의존성·PATH·환경 변수가 맞아야 하고, 설정은 `source`로 현재 셸에 적용한다.

## 1. 파일시스템과 기본 명령

| 폴더 | 용도 |
| --- | --- |
| `/home` | 사용자 파일 |
| `/etc` | 시스템 설정 |
| `/var/log` | 로그 |
| `/dev` | 장치 (`/dev/ttyUSB0` 등) |
| `/tmp` | 임시 파일 |

- 절대 경로는 `/`부터, 상대 경로는 현재 위치부터. 리눅스는 대소문자를 구분한다.
- `rm`은 휴지통이 없다. `cp -i`, `mv -i`, `rm -i`로 확인 후 진행한다.
- `find`는 이름으로, `grep`은 내용으로 찾는다.
- `'작은따옴표'`는 글자 그대로, `"큰따옴표"`는 `$변수`를 값으로 바꾼다.

## 2. 권한과 프로세스

권한 10글자 = 종류 1 + 소유자 3 + 그룹 3 + 그 외 3. `r=4, w=2, x=1`을 더해 숫자로 쓴다.

```python
def to_octal(perm):            # "rw-r--r--" -> 644
    value = {"r": 4, "w": 2, "x": 1, "-": 0}
    return "".join(str(sum(value[c] for c in perm[i:i + 3])) for i in (0, 3, 6))

print(to_octal("rw-r--r--"), to_octal("rwxr-xr-x"), to_octal("rwx------"))   # 644 755 700
```

- 777과 불필요한 `sudo`는 금지. `sudo`로 만든 파일은 root 것이 되어 내 계정으로 못 고친다.
- 로봇 USB 장치는 `dialout` 그룹 소유다: `sudo usermod -aG dialout $USER` 후 다시 로그인.
- 프로그램은 저장된 코드, 프로세스는 실행 중인 인스턴스(PID).
- Ctrl+C는 종료(SIGINT), Ctrl+Z는 정지(SIGTSTP). 정지한 로봇 노드를 방치하지 않는다.
- 시그널로 끝난 프로세스의 종료 상태 = 128 + 시그널 번호.

```bash
mkdir -p /tmp/til && cd /tmp/til
printf '#!/bin/bash\necho robot permission check OK\n' > demo.sh
chmod 644 demo.sh
./demo.sh 2>/dev/null || echo "실행 권한 없음: $?"      # 126
chmod u+x demo.sh && ./demo.sh                          # robot permission check OK

sleep 300 &
PID=$!
kill -TERM "$PID"; wait "$PID"
echo "종료 상태: $?"                                     # 143 = 128 + 15 (SIGTERM)
```

## 3. 로그와 실행 환경

| 번호 | 이름 | 뜻 |
| --- | --- | --- |
| 0 | stdin | 입력 |
| 1 | stdout | 일반 출력 |
| 2 | stderr | 오류 출력 |

`>` 덮어쓰기, `>>` 이어쓰기, `2>` 오류만, `2>&1` 둘 다 한 곳으로. 파이프 `|`는 stdout만 넘긴다.

```bash
cd /tmp/til
cat > sample.log <<'LOG'
10:00:01 INFO LIDAR Start
10:00:04 ERROR LIDAR Timeout
10:00:05 ERROR CAMERA Frame_dropped
10:00:06 ERROR LIDAR Timeout
10:00:07 WARN IMU Drift
10:00:08 ERROR LIDAR Timeout
LOG
# 어느 센서가 몇 번 오류를 냈나: 고르기 → 칸 꺼내기 → 모으기 → 세기 → 순위
grep 'ERROR' sample.log | cut -d ' ' -f 3 | sort | uniq -c | sort -nr
#   3 LIDAR
#   1 CAMERA

ROBOT_NAME=robot01
bash -c 'echo "자식: <$ROBOT_NAME>"'     # 자식: <>   셸 변수는 안 넘어감
export ROBOT_NAME
bash -c 'echo "자식: <$ROBOT_NAME>"'     # 자식: <robot01>
```

- `bash env.sh`는 자식 셸에서 실행되고 사라진다. `source ./env.sh`는 현재 셸에 적용된다.
- ROS 2의 `source /opt/ros/<배포판>/setup.bash`도 같은 원리다. 매번 필요하면 `~/.bashrc`에 둔다.
- `command not found`(127)는 PATH에 없다는 뜻. 현재 폴더의 파일은 `./`로 실행한다.

## 4. 원격 개발과 로봇 장치

- 접속 3조건: 네트워크 경로(ping) → TCP 수신(`Connection refused`면 ✖) → 사용자 인증(`Permission denied`면 ✖)
- SSH 첫 접속 때 호스트 키 지문으로 서버를 확인한다. 확인한 서버는 `~/.ssh/known_hosts`에 남는다.
- 공개키 인증: `ssh-keygen` → `ssh-copy-id` → `ssh -i`. 개인키(600)는 절대 공유하지 않는다.
- `scp`의 포트 옵션은 대문자 `-P`, `ssh`는 소문자 `-p`. 콜론 있는 쪽이 원격이다.
- 장치 문제는 물리 → `lsusb` → 드라이버 → `/dev` → 권한 → 프로그램 설정 → 데이터 순으로 본다.
- `ttyUSB0` 번호는 연결 순서로 바뀐다. `/dev/serial/by-id`나 udev 규칙으로 고정 이름을 쓴다.

## 5. 부록: 10이 13이 되기까지 (컴퓨터 구조)

- 같은 `x + 3`도 ISA(x86-64, ARM64)마다 기계어가 달라 실행 파일을 따로 빌드한다.
- CPU는 Fetch → Decode → Execute → Write Back을 반복한다 (LOAD → ADD → STORE).
- 메모리 계층: 레지스터 → L1 → L2 → L3 → RAM → SSD. 지역성 덕분에 작은 캐시로도 잘 맞는다.
- CPU는 지연(Latency), GPU는 처리량(Throughput)에 최적화되어 있다.

```python
# 반가산기(합 = XOR, 올림 = AND)를 이어 4비트 덧셈 만들기
def add4(a, b):
    carry, result = 0, 0
    for i in range(4):
        x, y = (a >> i) & 1, (b >> i) & 1
        result |= (x ^ y ^ carry) << i
        carry = (x & y) | (carry & (x ^ y))
    return result

print(f"{10:04b} + {3:04b} = {add4(10, 3):04b} = {add4(10, 3)}")   # 1010 + 0011 = 1101 = 13
print(ord("1"), ord("0"))                                          # 49 48: 키보드의 '1' '0'은 글자다
```

## 다음에 확인할 것

- [ ] 터틀봇에서 `uname -m`으로 아키텍처 확인 (ARM64면 PC 빌드 결과를 그대로 못 씀)
- [ ] `~/.ssh/config`로 로봇 접속을 이름 하나로 줄이기
