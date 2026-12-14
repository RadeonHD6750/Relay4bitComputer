# 계전기 컴퓨터 테스트 프로그램 설계서 (Arduino Mega 2560)

> 상태: **설계 단계 (구현 전)**
> 대상: Relay4bitComputer 의 ALU / Decoder / LogicBlock / Register 하드웨어 검증
> 회로 설계 도구: KiCad (핀 매핑 표는 회로도 넷 이름과 맞춰 관리)

---

## 1. 목적

수제 계전기 컴퓨터의 각 구성품을 아두이노 메가 2560의 GPIO로 구동/관측하여 자동 테스트한다.
PC 터미널(UART)에서 `:명령어`를 입력하면 해당 모듈의 테스트가 실행되고, 결과가 표로 출력된다.

| 모듈 | 명령어 | 이번 범위 |
|---|---|---|
| ALU | `:alu` | **설계 + 구현 대상** |
| Decoder | `:decoder` | header 자리만 확보 |
| Logic Block | `:logicblock` | header 자리만 확보 |
| Register | `:register` | header 자리만 확보 |

---

## 2. UART 명령어 규격

- 통신: `Serial` (USB, 115200 bps 권장), 줄 단위(`\n` 또는 `\r\n`)로 명령 수신
- 명령 형식: `:<모듈> [인자...]`

### 2.1 `:alu <bits> <count>`

| 인자 | 의미 | 범위 | 예 |
|---|---|---|---|
| bits | 데이터 비트 수 | 1 ~ 8 | 8 |
| count | 테스트 반복 횟수 | 1 ~ 65535 | 10 |

예) `:alu 8 10` → 8bit, 10회 테스트

### 2.2 보조 명령 (제안)

| 명령 | 동작 |
|---|---|
| `:help` | 명령어 목록 출력 |
| `:abort` | 진행 중인 테스트 중단 |
| `:alu pins` | ALU 핀 매핑 표 출력 (배선 확인용) |

### 2.3 에러 응답

잘못된 명령/인자, 이미 테스트 진행 중(busy), 범위 초과 시 한 줄 오류 메시지를 출력하고 상태는 IDLE 유지.

---

## 3. ALU 테스트 상세

### 3.1 GPIO 정의 (1bit = GPIO 1개)

| 구분 | 신호 | 개수 | 방향(아두이노 기준) |
|---|---|---|---|
| 입력 | A[7:0] | 8 | OUTPUT |
| 입력 | B[7:0] | 8 | OUTPUT |
| 제어 | Carry-in (강제 주입) | 1 | OUTPUT |
| 제어 | From Flag Register Carry | 1 | OUTPUT |
| 제어 | Invert Carry | 1 | OUTPUT |
| 제어 | Sign (B 1의 보수) | 1 | OUTPUT |
| 출력 | RESULT[7:0] | 8 | INPUT |
| 출력 | Flag Sign | 1 | INPUT |
| 출력 | Flag Carry | 1 | INPUT |
| 출력 | Flag Zero | 1 | INPUT |
| | **합계** | **31핀** | |

Mega 2560은 디지털 54 + 아날로그(A0~A15, 디지털로 사용 가능) 16 = 70핀이므로 충분하다.
**핀 번호는 `alu_pins.h` 한 곳에서만 정의**하고, 배열(`ALU_PIN_A[8]` 등)로 노출한다.

핀 선택 시 피할 것: D0/D1(USB 시리얼), D13(온보드 LED), 이후 Serial1~3 사용 가능성이 있는 D14~D19, I2C(D20/D21), SPI(D50~D53).
예비로 아날로그 핀 1개(예: A15)는 미연결로 남겨 난수 시드용으로 쓴다.

### 3.2 신호 동작 정의

```
Carry-read   = FromFlagRegCarry XOR InvertCarry
B_eff        = Sign ? (~B) & 0xFF : B          // 입력 B 1의 보수
```

- `Sign=1, Carry-in=1` → `A + ~B + 1 = A - B`
- Flag Sign = 결과 최상위 비트(bit7)
- Flag Carry = 가산 결과 carry-out
- Flag Zero = 결과 8bit 전체가 0

### 3.3 기대값 계산 모델 (아두이노 내부)

```c
// 의사 코드 — 구현 시 alu_model.c 에 위치
uint8_t  carry_read = from_flag_carry ^ invert_carry;
uint8_t  b_eff      = sign ? (uint8_t)~B : B;
uint16_t sum        = (uint16_t)A + b_eff + (carry_in | carry_read);   // ※ 확인 필요 (§8-Q1)
exp_result = (uint8_t)sum;
exp_carry  = (sum >> 8) & 1;
exp_sign   = (exp_result >> 7) & 1;
exp_zero   = (exp_result == 0);
```

검증 예: `A=1, B=1, Carry-in=1`, 나머지 0 → 결과 3, Sign/Carry/Zero = 0 ✔ (요구사항 예시와 일치)

### 3.4 테스트 1회 절차

1. 난수로 A, B, Carry-in, FromFlagCarry, InvertCarry, Sign 초기화
   (bits < 8 이면 A, B 는 하위 bits 만 랜덤, 상위는 0 — §8-Q2)
2. 기대값(RESULT, Flag S/C/Z) 계산
3. 입력/제어 핀 출력 (HIGH/LOW)
4. 릴레이 안정화 대기 (`settle_ms`, 논블로킹)
5. 출력 핀 샘플링 (RESULT 8bit, Flag S/C/Z)
6. 기대값과 비교 → PASS/FAIL 판정
7. 결과 한 줄을 표에 출력
8. count 도달 전이면 1번으로, 도달하면 요약 출력 후 IDLE 복귀

### 3.5 출력 형식 (예시)

```
:alu 8 10  (settle=50ms)
 #  | A    B    CI FC IC SG | EXP  S C Z | ACT  S C Z | RES
----+----------------------+------------+------------+-----
 1  | 0x01 0x01  1  0  0  0 | 0x03 0 0 0 | 0x03 0 0 0 | PASS
 2  | 0xF0 0x20  0  1  1  1 | 0xD0 1 1 0 | 0xD0 1 0 0 | FAIL (CARRY)
...
SUMMARY: 10 tests, 9 PASS, 1 FAIL
```

FAIL 시 어떤 항목이 틀렸는지(RESULT bit 위치, SIGN/CARRY/ZERO) 같이 표기하면 배선 디버깅에 유리하다.

---

## 4. 소프트웨어 구조

### 4.1 계층

```
 [ .ino ]  setup()/loop() — *_Task() 호출만 수행
     │
 [ UART 계층 ]   uart_cmd  : 줄 수신/토큰 분리
     │
 [ 명령 계층 ]   cmd_dispatch → cmd_alu / cmd_decoder / cmd_logicblock / cmd_register
     │              (인자 파싱·검증 후 기능 모듈에 "요청" 전달)
     │
 [ 기능 계층 ]   alu_Task (상태머신) + alu_model / alu_gpio / alu_report
     │
 [ 공통 계층 ]   gpio_util, rng_util, console_table
```

### 4.2 파일 목록 (Arduino 스케치 폴더 내 평면 배치)

Arduino IDE는 스케치 폴더의 `.c/.h`를 함께 빌드한다. `.ino`(C++)에서 `.c` 함수를 부르므로 모든 헤더에 `extern "C"` 가드를 넣는다.

```
relay_tester/
├─ relay_tester.ino          # setup/loop, *_Task() 호출만
│
├─ uart_cmd.c/.h             # 줄 입력 버퍼, 토큰 분리, uart_Task()
├─ cmd_dispatch.c/.h         # ":xxx" → 해당 cmd_* 핸들러 연결, :help, :abort
│
├─ cmd_alu.c/.h              # :alu 인자 파싱/검증 → alu_Request()
├─ cmd_decoder.h             # (자리 확보) 선언만
├─ cmd_logicblock.h          # (자리 확보)
├─ cmd_register.h            # (자리 확보)
│
├─ alu_task.c/.h             # alu_Task() 상태머신, 요청/중단 API
├─ alu_pins.h                # ALU 핀 번호 정의 (유일한 정의 위치)
├─ alu_model.c/.h            # 기대값 계산(순수 함수, 하드웨어 무관)
├─ alu_gpio.c/.h             # 입력 구동 / 출력 샘플링
├─ alu_report.c/.h           # 표 헤더/행/요약 출력
│
├─ decoder_task.h            # (자리 확보) decoder_Task() 선언
├─ logicblock_task.h         # (자리 확보) logicblock_Task() 선언
├─ register_task.h           # (자리 확보) register_Task() 선언
│
├─ gpio_util.c/.h            # 핀 배열 일괄 pinMode / bus write / bus read
├─ rng_util.c/.h             # 시드 초기화, 랜덤 비트 생성
└─ test_config.h             # 공통 상수 (baud, settle_ms 기본값, 라인버퍼 크기 등)
```

### 4.3 `.ino` 형태

```cpp
void setup() {
  uart_Init();
  alu_Init();
  // decoder_Init(); ... (추가 시 한 줄씩)
}

void loop() {
  uart_Task();        // 입력 수신 → 명령 디스패치
  alu_Task();
  // decoder_Task();
  // logicblock_Task();
  // register_Task();
}
```

새 모듈 추가 = 파일 세트 추가 + `.ino`에 `_Init/_Task` 한 줄 추가.

### 4.4 `alu_Task()` 상태머신 (논블로킹)

릴레이 안정화 대기를 `delay()`로 막으면 UART 수신(`:abort`)이 멈추므로 `millis()` 기반으로 구현한다.

```
IDLE ──(alu_Request)──► PREPARE (랜덤 생성 + 기대값 계산)
                           │
                       APPLY (핀 출력)
                           │
                       SETTLE (millis 경과 대기)
                           │
                       SAMPLE (출력 핀 읽기)
                           │
                       COMPARE + REPORT_ROW
                           │
              count 미달 ──┴── 도달 → REPORT_SUMMARY → IDLE
```

- `alu_Request(bits, count)` : IDLE이 아니면 busy 반환
- `alu_Abort()` : 입력 핀을 모두 LOW로 되돌리고 IDLE
- 테스트 종료 시 입력 핀 LOW 복귀(릴레이 코일 보호/안전 상태)

### 4.5 핵심 구조체 (초안)

```c
typedef struct {
  uint8_t a, b;
  uint8_t carry_in, from_flag_carry, invert_carry, sign;
} alu_input_t;

typedef struct {
  uint8_t result;
  uint8_t flag_sign, flag_carry, flag_zero;
} alu_output_t;

typedef struct {
  uint8_t  bits;
  uint16_t count, done, pass, fail;
  uint16_t settle_ms;
} alu_ctx_t;
```

### 4.6 확장 방침 (decoder / logicblock / register)

- 지금은 `*_task.h` 에 `void xxx_Init(void); void xxx_Task(void);` 선언만 두고, `cmd_*.h` 에 요청 함수 선언만 둔다.
- `cmd_dispatch` 의 명령 테이블에 항목(`":decoder"` 등)만 미리 등록해 두면, 미구현 시 "not implemented" 를 출력하도록 한다.

---

## 5. 하드웨어 연동 시 주의사항

1. **전압/전류**: GPIO 출력(5V, 핀당 약 20mA 한도)으로 릴레이 코일을 직접 구동하지 말 것.
   ALU 입력이 릴레이 코일을 구동하는 구조라면 트랜지스터/ULN2803 등 드라이버가 필요하다. (HJ1R-2C 코일 정격은 데이터시트로 확인 필요)
2. **출력 읽기 레벨**: 릴레이 접점 출력이 플로팅이 될 수 있다. 외부 풀다운(또는 풀업 + 논리 반전)을 두고, 소프트웨어에는 `ALU_OUT_ACTIVE_LEVEL` 매크로로 극성을 분리해 둔다.
3. **접지 공통**: 아두이노 GND와 릴레이 회로 GND 연결 필수.
4. **안정화 시간**: 릴레이 동작시간 + 8단 리플 캐리 전파 시간을 고려해 `settle_ms` 기본값을 넉넉히(예: 50ms) 두고, 실측 후 조정. 필요하면 `:alu <bits> <count> [settle_ms]` 로 확장.
5. **플래그 레지스터 연동**: `From Flag Register Carry` 는 이번 테스트에서는 **아두이노가 직접 구동하는 입력 핀**으로 취급(플래그 레지스터 실물 연동 아님).

---

## 6. 구현 순서 (제안)

| 단계 | 내용 | 확인 방법 |
|---|---|---|
| 1 | 스케치 뼈대 + `uart_cmd` + `cmd_dispatch` (`:help`, 미구현 명령 응답) | 시리얼 모니터에서 명령 echo |
| 2 | `alu_model` 구현 | 하드웨어 없이 고정 벡터 몇 개로 기대값 출력(예: 1+1+1=3) |
| 3 | `gpio_util` + `alu_pins.h` + `alu_gpio` | LED/멀티미터로 핀 구동, 루프백 점퍼로 입출력 확인 |
| 4 | `alu_task` 상태머신 + `alu_report` 표 출력 | `:alu 8 10` 전체 흐름 |
| 5 | 에러 처리, `:abort`, `:alu pins` | 비정상 입력/중단 시험 |
| 6 | 나머지 모듈 header 자리 정리 | 빌드 통과 |

---

## 7. 테스트 프로그램 자체 검증 방안

- **모델 단독 검증**: `alu_model` 은 하드웨어와 무관한 순수 함수이므로, 경계값(0+0, 0xFF+1, 0x80 부호, A-B 에서 A=B)을 고정 벡터로 확인.
- **루프백 모드(옵션)**: 출력 핀을 입력 핀에 점퍼로 연결하는 식의 단순 배선 검증 모드. 실제 ALU 연결 전 핀 매핑 실수를 걸러낸다.

---

## 8. 확인이 필요한 항목 (구현 전 결정)

| # | 질문 | 임시 가정 |
|---|---|---|
| Q1 | Carry-in(강제 주입)과 Carry-read 가 가산기 최하위 carry 로 어떻게 합쳐지는가? (OR? 별개 경로?) | `carry_in OR carry_read` |
| Q2 | `bits < 8` 일 때 하드웨어는 8bit 고정인데, 상위 비트는 어떻게 처리? (Sign=1 이면 B 상위 비트가 1로 반전됨) | 하드웨어 8bit 고정, A/B 하위 bits 만 랜덤·상위 0, 기대값은 8bit 기준 |
| Q3 | Flag Carry 의 의미: 뺄셈 시에도 순수 carry-out 그대로인가, borrow 로 반전하는가? | 순수 carry-out (반전 없음) |
| Q4 | 출력 핀 논리 극성(Active HIGH / LOW) | Active HIGH |
| Q5 | 실제 핀 번호 배정 (KiCad 회로도 또는 `relay_computer.xlsx` 기준) | `alu_pins.h` 에 임시 번호 배정 후 수정 |
| Q6 | UART 보레이트 | 115200 |
| Q7 | 난수 시드 | 미연결 아날로그 핀 + `micros()` 혼합 |

위 항목이 확정되면 §6 순서대로 구현을 시작한다.

---

## 9. 확정 사항 (2026-12-02)

| # | 결정 |
|---|---|
| Q1 | 최종 Carry = `Carry-in OR Carry-Read` (확정) |
| Q2 | ALU 하드웨어는 8bit 고정 (확정). `bits<8` 이면 A/B 하위 bits 만 랜덤, 기대값은 8bit 기준 |
| Q3 | Flag Carry = 순수 Carry-Out (SUB / Carry with SUB 구분은 micro-ROM 담당) |
| Q4 | 핀 배정은 Mega 2560 쪽만 지정 — `alu_pins.h` 참조 (A: D22~29, B: D30~37, 제어: D38~41, RESULT: D42~49, Flag S/C/Z: D2/D3/D4) |
| Q6/Q7 | 115200 bps, 시드는 A15(미연결) + micros() — 임시 가정 유지 |

---

## 10. 연산자 선택 비트 추가 (2026-12-02)

ALU 에 연산자 선택 5비트(상호배타, one-hot)를 추가했다.

| 신호 | 핀 | 동작 |
|---|---|---|
| OP Arithmetic | D5 | 가산 (감산은 Sign + Carry 조합) |
| OP XOR | D6 | 결과 = A XOR B |
| OP OR | D7 | 결과 = A OR B |
| OP AND | D8 | 결과 = A AND B |
| OP NOT | D9 | 결과 = NOT (대상은 아래 가정 참조) |

- 명령: `:alu <bits> <count> [settle_ms] [arith|xor|or|and|not|all]` (생략 시 `all` = 매 회 랜덤 연산자)
- 테스트 시 항상 한 개의 OP 핀만 HIGH 로 구동한다.
- **임시 가정 (확인 필요)**
  1. NOT 의 대상은 **A** (`~A`). B 라면 `alu_model.h` 의 `ALU_NOT_OF_B` 를 1 로 변경
  2. 논리 연산(XOR/OR/AND/NOT)에서는 Flag Carry 를 **비교하지 않음** (표에 `-` 로 표시). Sign/Zero 는 결과값 기준으로 비교
  3. 논리 연산 시 Carry-in / FromFlag / Invert / Sign 은 0 으로 고정하여 구동
  4. 연산자가 하나도 선택되지 않은 경우는 테스트하지 않음

---

## 11. ALU 확정 사항 + `:register` 추가 (2026-12-02)

### 11.1 ALU 가정 → 확정
- NOT 의 대상은 **A** (`~A`) — 확정
- 논리 연산(XOR/OR/AND/NOT)에서 Flag Carry, Carry-in, From Flag, Invert, Sign 은 **don't care**(0 으로 취급) — 확정
- 테스트 시 OP 5비트가 전부 0 인 경우는 없음(운용 중에는 가능) — 확정

### 11.2 `:register [bits=4] [count=10] [settle_ms=50]`
예) `:register 4 100 50` = 4bit, 100회, settle 50ms. `:register pins` 로 핀 맵 출력.

| 신호 | 핀 | 방향 |
|---|---|---|
| Data[N-1:0] | D54~D61 (하위 N개 사용) | 양방향 (Write 구간만 OUT) |
| Read | D62 | OUT |
| Write | D63 | OUT |

1회 테스트 절차 (settle = 50ms 일 때 총 150ms):
1. 이전 값과 다른 랜덤 N bit 값 생성 (write 실패를 구분하기 위함)
2. **WRITE** : Data 구동 → Write=1, `settle_ms` 유지
3. **IDLE** : Write=0, Data 버스 해제(입력), Read=0, `settle_ms` 유지 (write 후 1클럭 유휴)
4. **READ** : Read=1, `settle_ms` 유지 후 Data 샘플링 → Read=0
5. write 값과 read 값 비교 → PASS/FAIL (틀린 비트는 xor 마스크로 표시)

- ALU 테스트와 동시 실행은 거부한다(`:abort` 로 두 테스트 모두 중단).
- 파일: `cmd_register.c/h`, `register_task.c/h`, `register_gpio.c/h`, `register_report.c/h`, `register_pins.h`
- **임시 가정**: Data 는 write/read 공용 버스(단일 N bit)로 보고, 유휴 구간에는 버스를 해제한다.

---

## 12. 입력단 포토커플러(PC817) 반영 (2026-12-05)

릴레이 출력 → PC817 모듈(출력측 점퍼 쇼트, V1 풀업) → 아두이노 입력.

| 릴레이 출력 | 포토커플러 | 아두이노 핀 | 논리값 |
|---|---|---|---|
| OFF | OFF (오픈드레인) | HIGH (풀업) | 0 |
| ON | ON | LOW (GND) | 1 |

- 입력 핀(ALU RESULT / Flag S·C·Z, Register Data 읽기)은 `INPUT_PULLUP` + **LOW = 논리 1** 로 해석
- 변경 위치는 `test_config.h` 의 `OUT_ACTIVE_LEVEL = LOW`, `OUT_PIN_MODE = INPUT_PULLUP` 두 줄뿐 (모든 입력 코드가 이 매크로를 사용)
- 구동용 출력 핀(A, B, 제어, OP, Read, Write, Data 쓰기)은 반전 없음
- 배선 주의: 모듈 출력측 V1 은 아두이노 **5V 이하**에 연결, 출력측 G 는 아두이노 GND 와 공통
- Register Data 가 쓰기/읽기 공용 핀이면, 쓰기 구간에서는 아두이노가 구동하고 읽기·유휴 구간에서는 풀업 입력으로 해제됨

---

## 13. ALU 핀 재배치 — 2열 헤더 한 줄 배선 (2026-12-13)

> 이 절의 핀 번호가 §9, §10 의 ALU 핀 번호보다 **우선**한다. (기준 파일: `alu_pins.h`)

Mega 2560 의 D22~D53 은 2열 헤더(짝수 열 / 홀수 열)이므로, 버스 하나를 한 열에 배치했다.

| 열 | 핀 | 신호 |
|---|---|---|
| 짝수 | 22 24 26 28 30 32 34 36 | A[0..7] (OUT) |
| 짝수 | 38 40 42 44 46 48 50 52 | RESULT[0..7] (IN) |
| 홀수 | 23 25 27 29 31 33 35 37 | B[0..7] (OUT) |
| 홀수 | 39 41 43 45 | Carry-in, From Flag Carry, Invert Carry, Sign (OUT) |
| 홀수 | 47 49 51 | Flag Sign, Flag Carry, Flag Zero (IN) |
| 홀수 | 53 | 예비 |
| 단일 열 | D2 D3 D4 D5 D6 | OP Arithmetic, XOR, OR, AND, NOT (OUT) |

- Register 핀(D54~D63, A0~A9)은 변경 없음. ALU 와 Register 의 핀 중복 없음(자동 검사 완료).
- 이후 핀 변경은 `alu_pins.h` 의 BASE/STRIDE 값만 수정하면 된다.

---

## 14. ALU 제어/OP/Flag 핀 재배정 (2026-12-13)

> 이 절이 §13 의 제어/OP/Flag 핀 번호보다 **우선**한다. (A, B, RESULT 는 §13 그대로)

| 신호 | 핀 | 방향 |
|---|---|---|
| Carry-in / From Flag Carry / Invert Carry / Sign | D39 / D41 / D43 / D45 | OUT |
| OP Arithmetic / XOR / OR / AND | D47 / D49 / D51 / D53 | OUT |
| OP NOT | D5 (※ 임시 배정, 확인 필요) | OUT |
| Flag Sign / Carry / Zero | D2 / D3 / D4 | IN |

---

## 15. 사용 안 하는 핀 목록 (2026-12-13)

`alu_pins.h` 의 `ALU_UNUSED_PIN_LIST` 에 핀(또는 `ALU_PIN_*` 매크로)을 쉼표로 나열하면 그 핀은 사용하지 않는다. 기본값은 `ALU_PIN_OP_NOT,` (OP NOT 미사용).

```c
#define ALU_UNUSED_PIN_LIST  ALU_PIN_OP_NOT, ALU_PIN_FLAG_ZERO,   // 예
#define ALU_UNUSED_PIN_LIST                                        // 비우면 전부 사용
```

| 종류 | 미사용 시 동작 |
|---|---|
| 구동 핀 (A/B 비트, Carry-in, From Flag, Invert, Sign) | pinMode/구동 안 함. 해당 값은 항상 0 으로 생성 |
| 입력 핀 (RESULT 비트, Flag S/C/Z) | pinMode/읽기 안 함. 비교 제외(don't care), 표에는 `-` |
| OP 핀 | 해당 연산은 랜덤 선택에서 제외. `:alu ... not` 처럼 직접 지정하면 에러. 전부 미사용이면 에러 |

- 시작 시 결과 표 위에 `unused: OP_NOT, ...` 형태로 미사용 목록을 출력한다. `:alu pins` 에서도 표시.
- 제한: RESULT 비트를 미사용으로 한 경우 Sign/Zero Flag 기대값은 8bit 전체 결과 기준이다. 실제 회로와 다르면 해당 Flag 도 미사용으로 지정할 것.
- 현재는 ALU 만 적용. Register 핀에 같은 방식이 필요하면 `register_pins.h` 에 추가 예정.
