// PneuStep 双阀气路控制（每组：1 个进气阀 + 1 个出气阀）
// 串口波特率 115200，每条指令以换行符结尾（串口监视器选 "Newline" 或 "Both NL & CR"）
// 指令：grass / sand / engine / stone / crab / static110 / static011 / static111 / ocean / stop / help
// 假设：引脚 HIGH = 阀门打开，LOW = 阀门关闭

// ===== Pins =====
const byte PINS_IN[]  = {2, 4, 6, 8, 10};
const byte PINS_OUT[] = {3, 5, 7, 9, 11};
const byte NUM_GROUPS = sizeof(PINS_IN) / sizeof(PINS_IN[0]);

// ===== 可调参数 =====
const unsigned long VIBRATION_MS  = 1000;  // 振动模式的持续时间
const unsigned long STONE_FILL_MS = 50;    // stone / static：充气时间
const unsigned long STONE_HOLD_MS = 950;   // stone / static：保气时间
const unsigned long OCEAN_STEP_MS = 200;   // ocean：每组工作时间
const unsigned long EXHAUST_MS    = 300;   // 每个模式结束后、以及 stop 的排气时间

// 保气阶段进气阀的状态：LOW = 关闭（封住气），HIGH = 保持打开
const byte STONE_HOLD_IN = LOW;

// ===== 分组（true = 这一组参与工作）=====
const bool GROUPS_ALL[NUM_GROUPS] = {true,  true,  true,  true,  true};
const bool GROUPS_110[NUM_GROUPS] = {true,  true,  true,  false, false};
const bool GROUPS_011[NUM_GROUPS] = {false, false, true,  true,  true};
const bool OCEAN_A[NUM_GROUPS]    = {true,  true,  false, false, false};
const bool OCEAN_B[NUM_GROUPS]    = {false, false, true,  false, false};
const bool OCEAN_C[NUM_GROUPS]    = {false, false, false, true,  true};

// ===== 指令队列：运行中收到的普通指令先排队，运行结束后依次执行 =====
const byte QUEUE_SIZE = 4;
String queue[QUEUE_SIZE];
byte queueHead = 0;
byte queueCount = 0;

void enqueue(const String &cmd) {
  if (queueCount < QUEUE_SIZE) {
    queue[(queueHead + queueCount) % QUEUE_SIZE] = cmd;
    queueCount++;
    Serial.print(F("[queued] "));
    Serial.println(cmd);
  } else {
    Serial.print(F("[ignored] queue full: "));
    Serial.println(cmd);
  }
}

String dequeue() {
  String cmd = queue[queueHead];
  queueHead = (queueHead + 1) % QUEUE_SIZE;
  queueCount--;
  return cmd;
}

// 读取一行指令，去掉空白并转成小写
String readCommand() {
  String s = Serial.readStringUntil('\n');
  s.trim();
  s.toLowerCase();
  return s;
}

// 设置选中组的进气阀和出气阀；没有选中的组两个阀都关闭
void setValves(const bool groups[], byte inState, byte outState) {
  for (byte i = 0; i < NUM_GROUPS; i++) {
    digitalWrite(PINS_IN[i],  groups[i] ? inState  : LOW);
    digitalWrite(PINS_OUT[i], groups[i] ? outState : LOW);
  }
}

// 等待指定微秒数；期间收到 stop 立即返回 true，收到其他指令则排队
bool waitUs(unsigned long us) {
  unsigned long t0 = micros();
  while (micros() - t0 < us) {
    if (Serial.available()) {
      String cmd = readCommand();
      if (cmd == "stop") {
        return true;
      }
      if (cmd.length() > 0) {
        enqueue(cmd);
      }
    }
  }
  return false;
}

bool waitMs(unsigned long ms) {
  return waitUs(ms * 1000UL);
}

// 模式结束：关闭进气阀，打开出气阀排气，然后全部关闭
void finish(const bool groups[]) {
  setValves(groups, LOW, HIGH);
  delay(EXHAUST_MS);
  setValves(GROUPS_ALL, LOW, LOW);
}

// stop：所有组排气，然后全部关闭，并清空排队的指令
void stopAll() {
  finish(GROUPS_ALL);
  if (queueCount > 0) {
    Serial.print(F("[stop] cleared queued commands: "));
    Serial.println(queueCount);
  }
  queueCount = 0;
  queueHead = 0;
  Serial.println(F("[stop] exhausted all chambers, all valves closed"));
}

// 振动：出气阀常开，进气阀按指定频率开关（开、关时间各占一半）
bool vibrate(unsigned int hz) {
  unsigned long halfPeriodUs = 500000UL / hz;
  unsigned long cycles = hz * VIBRATION_MS / 1000UL;

  for (unsigned long n = 0; n < cycles; n++) {
    setValves(GROUPS_ALL, HIGH, HIGH);
    if (waitUs(halfPeriodUs)) return true;
    setValves(GROUPS_ALL, LOW, HIGH);
    if (waitUs(halfPeriodUs)) return true;
  }
  finish(GROUPS_ALL);
  return false;
}

// stone / static：先充气，再保气
bool staticPress(const bool groups[]) {
  setValves(groups, HIGH, LOW);
  if (waitMs(STONE_FILL_MS)) return true;
  setValves(groups, STONE_HOLD_IN, LOW);
  if (waitMs(STONE_HOLD_MS)) return true;
  finish(groups);
  return false;
}

// ocean：A -> B -> C 依次工作，工作组的进气阀和出气阀都打开
bool ocean() {
  setValves(OCEAN_A, HIGH, HIGH);
  if (waitMs(OCEAN_STEP_MS)) return true;
  setValves(OCEAN_B, HIGH, HIGH);
  if (waitMs(OCEAN_STEP_MS)) return true;
  setValves(OCEAN_C, HIGH, HIGH);
  if (waitMs(OCEAN_STEP_MS)) return true;
  finish(GROUPS_ALL);
  return false;
}

void printHelp() {
  Serial.println(F("=== PneuStep ready. Commands ==="));
  Serial.println(F("  grass      100 Hz vibration, all groups"));
  Serial.println(F("  engine      50 Hz vibration, all groups"));
  Serial.println(F("  sand         5 Hz vibration, all groups"));
  Serial.println(F("  stone      static press, all groups (= static111)"));
  Serial.println(F("  crab       static press, all groups (same as stone)"));
  Serial.println(F("  static111  static press, groups 1-5"));
  Serial.println(F("  static110  static press, groups 1-3"));
  Serial.println(F("  static011  static press, groups 3-5"));
  Serial.println(F("  ocean      wave A(1,2) -> B(3) -> C(4,5)"));
  Serial.println(F("  stop       abort now, exhaust all, close all valves"));
  Serial.println(F("  help       show this list"));
}

void printRun(const String &cmd, const __FlashStringHelper *desc) {
  Serial.print(F("[run] "));
  Serial.print(cmd);
  Serial.print(F(": "));
  Serial.println(desc);
}

void runCommand(const String &cmd) {
  bool known = true;
  bool aborted = false;

  if (cmd == "grass") {
    printRun(cmd, F("100 Hz vibration, all groups"));
    aborted = vibrate(100);
  } else if (cmd == "engine") {
    printRun(cmd, F("50 Hz vibration, all groups"));
    aborted = vibrate(50);
  } else if (cmd == "sand") {
    printRun(cmd, F("5 Hz vibration, all groups"));
    aborted = vibrate(5);
  } else if (cmd == "stone" || cmd == "crab" || cmd == "static111") {
    printRun(cmd, F("static press, groups 1-5"));
    aborted = staticPress(GROUPS_ALL);
  } else if (cmd == "static110") {
    printRun(cmd, F("static press, groups 1-3"));
    aborted = staticPress(GROUPS_110);
  } else if (cmd == "static011") {
    printRun(cmd, F("static press, groups 3-5"));
    aborted = staticPress(GROUPS_011);
  } else if (cmd == "ocean") {
    printRun(cmd, F("wave A -> B -> C"));
    aborted = ocean();
  } else if (cmd == "stop") {
    stopAll();
    return;
  } else if (cmd == "help") {
    printHelp();
    return;
  } else {
    known = false;
  }

  if (!known) {
    Serial.print(F("[error] unknown command: "));
    Serial.print(cmd);
    Serial.println(F("  (type help)"));
    return;
  }

  if (aborted) {
    Serial.print(F("[stop] aborted "));
    Serial.println(cmd);
    stopAll();
  } else {
    Serial.print(F("[done] "));
    Serial.println(cmd);
  }
}

void setup() {
  Serial.begin(115200);
  for (byte i = 0; i < NUM_GROUPS; i++) {
    pinMode(PINS_IN[i], OUTPUT);
    pinMode(PINS_OUT[i], OUTPUT);
    digitalWrite(PINS_IN[i], LOW);
    digitalWrite(PINS_OUT[i], LOW);
  }
  printHelp();
}

void loop() {
  String cmd;
  if (queueCount > 0) {
    cmd = dequeue();
  } else if (Serial.available()) {
    cmd = readCommand();
  } else {
    return;
  }

  if (cmd.length() > 0) {
    runCommand(cmd);
  }
}
