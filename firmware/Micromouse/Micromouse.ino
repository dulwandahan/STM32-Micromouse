// ============================================================
// MICROMOUSE — FLOOD FILL SOLVER (STM32 Compilation Fix 2)
// ============================================================
#include <Arduino.h>
#include <Wire.h>
#include <Adafruit_VL53L0X.h>
#include <SoftwareSerial.h>

// --- FIX FOR PIN NAMING ERRORS ---
// This maps PA1 to PA_1, PB0 to PB_0, etc., 
// depending on what your specific STM32 core requires.
#ifdef PA_1
  #define PA1 PA_1
  #define PA2 PA_2
  #define PA3 PA_3
  #define PA6 PA_6
  #define PA7 PA_7
  #define PA8 PA_8
  #define PA9 PA_9
  
  #define PB0 PB_0
  #define PB1 PB_1
  #define PB3 PB_3
  #define PB4 PB_4
  #define PB5 PB_5
  #define PB6 PB_6
  #define PB7 PB_7
  #define PB10 PB_10
  #define PB12 PB_12
  #define PB13 PB_13
  #define PB14 PB_14
  #define PB15 PB_15
#endif
// -----------------------------------

#define HC05_RX PB4
#define HC05_TX PB3
SoftwareSerial BTSerial(HC05_RX, HC05_TX);

#define LED_OK   PB14
#define LED_BAD  PB15

#define BTN_START PB12
#define BTN_STOP  PB13

#define MOTOR_STBY  PB0
#define MOTOR_AIN1  PA1
#define MOTOR_AIN2  PA2
#define MOTOR_PWMA  PA3
#define MOTOR_BIN1  PA7
#define MOTOR_BIN2  PB1
#define MOTOR_PWMB  PB10

#define ENCODER_LEFT_A   PA6
#define ENCODER_LEFT_B   PB5
#define ENCODER_RIGHT_A  PA9
#define ENCODER_RIGHT_B  PA8

// ============================================================
// GLOBAL VARIABLES (Moved up to fix scoping errors)
// ============================================================
float targetDistanceMM = 0.0f;
float commandDistanceMM = 0.0f;
bool exploring = false;
bool testStraight = false;

// ============================================================
// GEOMETRY
// ============================================================
const float WHEEL_DIAMETER_MM      = 34.0f;
const float WHEEL_CIRCUMFERENCE_MM = WHEEL_DIAMETER_MM * PI;
const float WHEELBASE_MM           = 103.0f;
const float CPR_NOMINAL            = 715.0f;
const float MM_PER_TICK_NOMINAL    = WHEEL_CIRCUMFERENCE_MM / CPR_NOMINAL;
const float DEG_PER_TICK_NOMINAL   = (MM_PER_TICK_NOMINAL / WHEELBASE_MM) * (180.0f / PI);

// ============================================================
// MAZE
// ============================================================
#define MAZE_SIZE 16
#define CELL_MM   180.0f   // must match your physical maze cell pitch

#define W_N 0x01
#define W_E 0x02
#define W_S 0x04
#define W_W 0x08

uint8_t walls[MAZE_SIZE][MAZE_SIZE];
uint8_t distMap[MAZE_SIZE][MAZE_SIZE];
uint8_t gx = 0, gy = 0;
uint8_t heading = 0;

const uint8_t GOAL_CELLS[4][2] = { {7,7}, {8,7}, {7,8}, {8,8} };
const uint8_t START_X = 0;
const uint8_t START_Y = 0;

// ============================================================
// CONFIG
// ============================================================
struct Config {
  int   drivePWM            = 50;
  int   driveMinPWM         = 40;
  int   turnPWM             = 50;
  int   turnMinPWM          = 40;

  float driveSlowdownMM     = 60.0f;
  float driveTolMM          = 1.0f;
  float startDeadbandMM     = 30.0f;
  float maxAngleErrDeg      = 5.0f;

  float straightKp          = 0.9f;
  float straightKi          = 0.02f;
  float straightKd          = 0.001f;
  float straightMaxCorr     = 15.0f;
  float straightDeadbandDeg = 0.5f;
  int   maxCorrPercent      = 20;

  long  turn90Ticks         = 500;
  long  turn180Ticks        = 1000;
  long  turnSlowAt          = 150;

  float frontWallMM         = 120.0f;
  float sideOpenMM          = 150.0f;
  float blockMM             = 190.0f;

  float degPerTick          = DEG_PER_TICK_NOMINAL;
  float mmPerTick           = MM_PER_TICK_NOMINAL;
  float distCorrA           = 1.23f;
  float distCorrB           = -0.00115f;

  int   streamIntervalMS    = 200;
  int   loopDelayMS         = 5;
};
Config cfg;

// ============================================================
// ENCODERS
// ============================================================
volatile long leftCount  = 0;
volatile long rightCount = 0;
int16_t lastRawLeft  = 0;
int16_t lastRawRight = 0;
HardwareTimer *leftTimer  = nullptr;
HardwareTimer *rightTimer = nullptr;

void configureEncoderPins() {
  __HAL_RCC_GPIOA_CLK_ENABLE();
  __HAL_RCC_GPIOB_CLK_ENABLE();
  GPIO_InitTypeDef g = {0};

  // Config PA8, PA9 (TIM1)
  g.Pin = GPIO_PIN_8 | GPIO_PIN_9;
  g.Mode = GPIO_MODE_AF_PP;
  g.Pull = GPIO_PULLUP;
  g.Speed = GPIO_SPEED_FREQ_HIGH;
  HAL_GPIO_Init(GPIOA, &g);
  
  // Config PA6, PB5 (TIM3)
  g.Pin = GPIO_PIN_6;
  HAL_GPIO_Init(GPIOA, &g);
  g.Pin = GPIO_PIN_5;
  HAL_GPIO_Init(GPIOB, &g);

  // For STM32F4 series, you would uncomment these lines:
  // GPIO_PinAFConfig(GPIOA, GPIO_PIN_8 | GPIO_PIN_9, GPIO_AF1_TIM1);
  // GPIO_PinAFConfig(GPIOA, GPIO_PIN_6, GPIO_AF2_TIM3);
  // GPIO_PinAFConfig(GPIOB, GPIO_PIN_5, GPIO_AF2_TIM3);
}

void setupEncoderTimer(HardwareTimer*& timer, TIM_TypeDef* inst) {
  if (inst == TIM3) __HAL_RCC_TIM3_CLK_ENABLE();
  if (inst == TIM1) __HAL_RCC_TIM1_CLK_ENABLE();
  timer = new HardwareTimer(inst);
  TIM_HandleTypeDef *h = timer->getHandle();
  h->Instance = inst; h->Init.Prescaler = 0;
  h->Init.CounterMode = TIM_COUNTERMODE_UP; h->Init.Period = 0xFFFF;
  h->Init.ClockDivision = TIM_CLOCKDIVISION_DIV1;
  h->Init.AutoReloadPreload = TIM_AUTORELOAD_PRELOAD_DISABLE;
  TIM_Encoder_InitTypeDef e = {0};
  e.EncoderMode = TIM_ENCODERMODE_TI12;
  e.IC1Polarity = TIM_ICPOLARITY_RISING; e.IC1Selection = TIM_ICSELECTION_DIRECTTI;
  e.IC1Prescaler = TIM_ICPSC_DIV1; e.IC1Filter = 3;
  e.IC2Polarity = TIM_ICPOLARITY_RISING; e.IC2Selection = TIM_ICSELECTION_DIRECTTI;
  e.IC2Prescaler = TIM_ICPSC_DIV1; e.IC2Filter = 3;
  HAL_TIM_Encoder_Init(h, &e);
  __HAL_TIM_SET_COUNTER(h, 0);
  HAL_TIM_Encoder_Start(h, TIM_CHANNEL_ALL);
}

void encodersInit() {
  configureEncoderPins();
  setupEncoderTimer(leftTimer,  TIM3);
  setupEncoderTimer(rightTimer, TIM1);
  lastRawLeft  = (int16_t)__HAL_TIM_GET_COUNTER(leftTimer->getHandle());
  lastRawRight = (int16_t)__HAL_TIM_GET_COUNTER(rightTimer->getHandle());
  leftCount = rightCount = 0;
}

void updateEncoderCounts() {
  int16_t rawLeft  = (int16_t)__HAL_TIM_GET_COUNTER(leftTimer->getHandle());
  int16_t rawRight = (int16_t)__HAL_TIM_GET_COUNTER(rightTimer->getHandle());
  leftCount  -= (int16_t)(rawLeft  - lastRawLeft);
  rightCount -= (int16_t)(rawRight - lastRawRight);
  lastRawLeft  = rawLeft;
  lastRawRight = rawRight;
}

void resetEncoders() {
  __HAL_TIM_SET_COUNTER(leftTimer->getHandle(),  0);
  __HAL_TIM_SET_COUNTER(rightTimer->getHandle(), 0);
  lastRawLeft = lastRawRight = 0;
  leftCount = rightCount = 0;
}

float getDistanceMM() {
  updateEncoderCounts();
  long avg = (leftCount + rightCount) / 2;
  return avg * cfg.mmPerTick;
}

float getAngleDeg() {
  updateEncoderCounts();
  long diff = (rightCount - leftCount);
  return diff * cfg.degPerTick;
}

float distFactor(float d) {
  float f = cfg.distCorrA + cfg.distCorrB * d;
  if (f < 0.3f) f = 0.3f;
  if (f > 1.5f) f = 1.5f;
  return f;
}

// ============================================================
// MOTORS
// ============================================================
void stopMotors() {
  analogWrite(MOTOR_PWMA, 0); analogWrite(MOTOR_PWMB, 0);
  digitalWrite(MOTOR_AIN1, LOW); digitalWrite(MOTOR_AIN2, LOW);
  digitalWrite(MOTOR_BIN1, LOW); digitalWrite(MOTOR_BIN2, LOW);
}

void motorsInit() {
  pinMode(MOTOR_STBY, OUTPUT); pinMode(MOTOR_AIN1, OUTPUT);
  pinMode(MOTOR_AIN2, OUTPUT); pinMode(MOTOR_PWMA, OUTPUT);
  pinMode(MOTOR_BIN1, OUTPUT); pinMode(MOTOR_BIN2, OUTPUT);
  pinMode(MOTOR_PWMB, OUTPUT);
  digitalWrite(MOTOR_STBY, HIGH);
  stopMotors();
}

void driveForwardLR(int l, int r) {
  l = constrain(l, 0, 255); r = constrain(r, 0, 255);
  digitalWrite(MOTOR_AIN1, HIGH); digitalWrite(MOTOR_AIN2, LOW);
  digitalWrite(MOTOR_BIN1, HIGH); digitalWrite(MOTOR_BIN2, LOW);
  analogWrite(MOTOR_PWMA, r); analogWrite(MOTOR_PWMB, l);
}

void driveBackwardLR(int l, int r) {
  l = constrain(l, 0, 255); r = constrain(r, 0, 255);
  digitalWrite(MOTOR_AIN1, LOW); digitalWrite(MOTOR_AIN2, HIGH);
  digitalWrite(MOTOR_BIN1, LOW); digitalWrite(MOTOR_BIN2, HIGH);
  analogWrite(MOTOR_PWMA, r); analogWrite(MOTOR_PWMB, l);
}

void driveWheelsPhysical(int pwmLeft, int pwmRight) {
  pwmLeft  = constrain(pwmLeft,  -255, 255);
  pwmRight = constrain(pwmRight, -255, 255);
  if (pwmLeft >= 0) { digitalWrite(MOTOR_BIN1, HIGH); digitalWrite(MOTOR_BIN2, LOW); analogWrite(MOTOR_PWMB, pwmLeft); }
  else              { digitalWrite(MOTOR_BIN1, LOW);  digitalWrite(MOTOR_BIN2, HIGH); analogWrite(MOTOR_PWMB, -pwmLeft); }
  if (pwmRight >= 0){ digitalWrite(MOTOR_AIN1, HIGH); digitalWrite(MOTOR_AIN2, LOW); analogWrite(MOTOR_PWMA, pwmRight); }
  else              { digitalWrite(MOTOR_AIN1, LOW);  digitalWrite(MOTOR_AIN2, HIGH); analogWrite(MOTOR_PWMA, -pwmRight); }
}

// ============================================================
// LEDs
// ============================================================
void ledsInit() {
  pinMode(LED_OK, OUTPUT); pinMode(LED_BAD, OUTPUT);
  digitalWrite(LED_OK, LOW); digitalWrite(LED_BAD, LOW);
}
void ledOkPulse(uint16_t ms)   { digitalWrite(LED_OK, HIGH);  delay(ms); digitalWrite(LED_OK, LOW);  }
void ledBadPulse(uint16_t ms)  { digitalWrite(LED_BAD, HIGH); delay(ms); digitalWrite(LED_BAD, LOW); }
void ledBothPulse(uint16_t ms) { digitalWrite(LED_OK,HIGH); digitalWrite(LED_BAD,HIGH); delay(ms); digitalWrite(LED_OK,LOW); digitalWrite(LED_BAD,LOW); }
void setRunningLED(bool running) {
  digitalWrite(LED_OK,  running ? HIGH : LOW);
  digitalWrite(LED_BAD, running ? LOW  : HIGH);
}

// ============================================================
// MPU6050
// ============================================================
#define MPU_ADDR        0x68
#define MPU_REG_PWR     0x6B
#define MPU_REG_GYRO_Z  0x47
#define MPU_REG_WHOAMI  0x75
bool mpuReady = false;
float gyroZOffset = 0.0f;
float gyroZRate   = 0.0f;
float gyroZAngle  = 0.0f;
unsigned long lastGyroT = 0;

bool mpuWriteReg(uint8_t reg, uint8_t val) {
  Wire.beginTransmission(MPU_ADDR);
  Wire.write(reg); Wire.write(val);
  return Wire.endTransmission() == 0;
}
bool mpuReadRegs(uint8_t reg, uint8_t n, uint8_t* buf) {
  Wire.beginTransmission(MPU_ADDR); Wire.write(reg);
  if (Wire.endTransmission(false) != 0) return false;
  if (Wire.requestFrom((uint8_t)MPU_ADDR, n) != n) return false;
  for (uint8_t i = 0; i < n; i++) buf[i] = Wire.read();
  return true;
}
bool mpuInit() {
  uint8_t who = 0;
  if (!mpuReadRegs(MPU_REG_WHOAMI, 1, &who)) return false;
  mpuWriteReg(MPU_REG_PWR, 0x00); delay(50);
  mpuWriteReg(0x1B, 0x08);   // ±500 dps
  mpuWriteReg(0x1A, 0x02);   // DLPF
  return true;
}
float mpuReadGyroZ() {
  uint8_t b[2];
  if (!mpuReadRegs(MPU_REG_GYRO_Z, 2, b)) return 0.0f;
  int16_t raw = (int16_t)((b[0] << 8) | b[1]);
  return raw / 65.5f;
}
void mpuCalibrateGyro() {
  Serial.println("Calibrating gyro...");
  BTSerial.println("GYRO-CAL...");
  const int N = 400; float sum = 0;
  for (int i = 0; i < N; i++) { sum += mpuReadGyroZ(); delay(3); }
  gyroZOffset = sum / N;
  Serial.print("Gyro Z offset = "); Serial.println(gyroZOffset, 4);
}
void updateGyro() {
  if (!mpuReady) return;
  unsigned long now = micros();
  float dt = (now - lastGyroT) / 1e6f;
  if (lastGyroT == 0) dt = 0;
  lastGyroT = now;
  float raw = mpuReadGyroZ() - gyroZOffset;
  if (fabsf(raw) < 0.2f) raw = 0.0f;
  gyroZRate = raw;
  if (dt > 0 && dt < 0.5f) gyroZAngle += raw * dt;
}

// ============================================================
// TOF / MUX
// ============================================================
#define TCAADDR 0x70
#define CH_LEFT45   0
#define CH_FRONT    1
#define CH_RIGHT45  6
Adafruit_VL53L0X sensorLeft45, sensorFront, sensorRight45;
bool readyLeft45 = false, readyFront = false, readyRight45 = false;
#define MAX_RANGE_MM 1200
#define MIN_RANGE_MM 30
#define TIMING_BUDGET_US 33000

void tcaSelect(uint8_t ch) {
  Wire.beginTransmission(TCAADDR); Wire.write(1 << ch); Wire.endTransmission();
}
void tcaDisableAll() {
  Wire.beginTransmission(TCAADDR); Wire.write(0x00); Wire.endTransmission();
}
int16_t readTof(Adafruit_VL53L0X* s, uint8_t ch, bool ready) {
  if (!ready) return -1;
  tcaSelect(ch);
  VL53L0X_RangingMeasurementData_t m;
  s->rangingTest(&m, false);
  tcaDisableAll();
  if (m.RangeStatus != 0) return MAX_RANGE_MM;
  int16_t mm = m.RangeMilliMeter;
  if (mm < MIN_RANGE_MM) mm = MIN_RANGE_MM;
  if (mm > MAX_RANGE_MM) mm = MAX_RANGE_MM;
  return mm;
}
int16_t readFront() { return readTof(&sensorFront,   CH_FRONT,   readyFront);   }
int16_t readLeft()  { return readTof(&sensorLeft45,  CH_LEFT45,  readyLeft45);  }
int16_t readRight() { return readTof(&sensorRight45, CH_RIGHT45, readyRight45); }

void initTof() {
  Wire.setSDA(PB7); Wire.setSCL(PB6);
  Wire.begin(); Wire.setClock(100000); Wire.setTimeout(50);
  tcaDisableAll(); delay(5);
  Wire.beginTransmission(TCAADDR);
  if (Wire.endTransmission() != 0) { Serial.println("MUX NOT FOUND"); BTSerial.println("MUX-MISSING"); return; }
  tcaSelect(CH_LEFT45);  delay(10);
  readyLeft45 = sensorLeft45.begin(0x29);
  if (readyLeft45) sensorLeft45.setMeasurementTimingBudgetMicroSeconds(TIMING_BUDGET_US);
  tcaDisableAll(); delay(5);
  tcaSelect(CH_FRONT);   delay(10);
  readyFront = sensorFront.begin(0x29);
  if (readyFront) sensorFront.setMeasurementTimingBudgetMicroSeconds(TIMING_BUDGET_US);
  tcaDisableAll(); delay(5);
  tcaSelect(CH_RIGHT45); delay(10);
  readyRight45 = sensorRight45.begin(0x29);
  if (readyRight45) sensorRight45.setMeasurementTimingBudgetMicroSeconds(TIMING_BUDGET_US);
  tcaDisableAll(); delay(5);
  Serial.print("ToF ready: L45="); Serial.print(readyLeft45);
  Serial.print(" F=");             Serial.print(readyFront);
  Serial.print(" R45=");           Serial.println(readyRight45);
}

// ============================================================
// STRAIGHT PID
// ============================================================
float straight_pidI = 0.0f;
float straight_prevE = 0.0f;
unsigned long straight_prevT = 0;

void straightStep() {
  float traveled = fabsf(getDistanceMM());
  int base = cfg.drivePWM;
  if (targetDistanceMM > 0.0f) {
    float remain = targetDistanceMM - traveled;
    if (remain < cfg.driveSlowdownMM) {
      base = (int)(cfg.drivePWM * (remain / cfg.driveSlowdownMM));
      if (base < cfg.driveMinPWM) base = cfg.driveMinPWM;
    }
  }
  float err = 0.0f;
  if (traveled >= cfg.startDeadbandMM) {
    err = getAngleDeg();
    if (fabsf(err) > cfg.maxAngleErrDeg)
      err = (err > 0) ? cfg.maxAngleErrDeg : -cfg.maxAngleErrDeg;
    if (fabsf(err) < cfg.straightDeadbandDeg) err = 0.0f;
  }
  unsigned long now = millis();
  float dt = (now - straight_prevT) / 1000.0f;
  straight_prevT = now;
  if (dt <= 0.0f) dt = 0.001f;
  float corr = 0.0f;
  if (err != 0.0f) {
    if (cfg.straightKi != 0.0f) {
      straight_pidI += err * dt;
      float iLimit = cfg.straightMaxCorr / (0.01f + fabsf(cfg.straightKi));
      straight_pidI = constrain(straight_pidI, -iLimit, iLimit);
    } else straight_pidI = 0.0f;
    float d = (err - straight_prevE) / dt;
    straight_prevE = err;
    corr = cfg.straightKp*err + cfg.straightKi*straight_pidI + cfg.straightKd*d;
    corr = constrain(corr, -cfg.straightMaxCorr, cfg.straightMaxCorr);
  } else { straight_pidI = 0.0f; straight_prevE = 0.0f; }
  int corrI = (int)corr;
  int maxCorr = base * cfg.maxCorrPercent / 100;
  if (corrI >  maxCorr) corrI =  maxCorr;
  if (corrI < -maxCorr) corrI = -maxCorr;
  int leftPWM  = base - corrI;
  int rightPWM = base + corrI;
  if (leftPWM  < 0) leftPWM  = 0;
  if (rightPWM < 0) rightPWM = 0;
  if (leftPWM  > 255) leftPWM  = 255;
  if (rightPWM > 255) rightPWM = 255;
  driveForwardLR(leftPWM, rightPWM);
}

// ============================================================
// TURNS
// ============================================================
void turnToTargets(long leftTarget, long rightTarget, const char* label) {
  resetEncoders(); delay(20); updateEncoderCounts();
  digitalWrite(MOTOR_STBY, HIGH);
  Serial.print("TURN "); Serial.println(label);
  unsigned long start = millis();
  const unsigned long TIMEOUT = 6000;
  const int   PWM_MIN   = cfg.turnMinPWM;
  const int   PWM_MAX   = cfg.turnPWM;
  const float SLOW_ZONE = (float)cfg.turnSlowAt;
  const float KP = 0.5f;

  while (true) {
    updateEncoderCounts();
    long eL = leftTarget - leftCount;
    long eR = rightTarget - rightCount;
    long aL = labs(eL); long aR = labs(eR);
    bool leftDone  = (leftTarget  >= 0) ? (leftCount  >= leftTarget)  : (leftCount  <= leftTarget);
    bool rightDone = (rightTarget >= 0) ? (rightCount >= rightTarget) : (rightCount <= rightTarget);
    if (leftDone && rightDone) { Serial.println("TURN OK"); break; }
    if (millis() - start > TIMEOUT) { Serial.println("TURN TIMEOUT"); break; }
    int pwmL = 0, pwmR = 0;
    if (!leftDone) {
      int signL = (leftTarget >= 0) ? 1 : -1;
      float mag = KP * (float)aL;
      if (mag < PWM_MIN) mag = PWM_MIN;
      if (mag > PWM_MAX) mag = PWM_MAX;
      if (aL < SLOW_ZONE) { mag = PWM_MAX * ((float)aL / SLOW_ZONE); if (mag < PWM_MIN) mag = PWM_MIN; }
      pwmL = signL * (int)mag;
    }
    if (!rightDone) {
      int signR = (rightTarget >= 0) ? 1 : -1;
      float mag = KP * (float)aR;
      if (mag < PWM_MIN) mag = PWM_MIN;
      if (mag > PWM_MAX) mag = PWM_MAX;
      if (aR < SLOW_ZONE) { mag = PWM_MAX * ((float)aR / SLOW_ZONE); if (mag < PWM_MIN) mag = PWM_MIN; }
      pwmR = signR * (int)mag;
    }
    driveWheelsPhysical(pwmL, pwmR);
    delay(2);
  }
  stopMotors(); digitalWrite(MOTOR_STBY, LOW); delay(100);
}

void turnLeft90()  { turnToTargets(-cfg.turn90Ticks, +cfg.turn90Ticks, "90L"); }
void turnRight90() { turnToTargets(+cfg.turn90Ticks, -cfg.turn90Ticks, "90R"); }
void turn180()     { turnToTargets(-cfg.turn180Ticks, +cfg.turn180Ticks, "180"); }

// ============================================================
// BLOCK SCAN — move one cell forward, sense walls
// ============================================================
bool moveOneCellScanning(bool& leftOpen, bool& rightOpen, bool& frontWall) {
  resetEncoders(); delay(20); updateEncoderCounts();
  straight_pidI = 0.0f; straight_prevE = 0.0f; straight_prevT = millis();
  digitalWrite(MOTOR_STBY, HIGH);

  unsigned long start = millis();
  targetDistanceMM = CELL_MM / distFactor(CELL_MM);

  leftOpen = rightOpen = frontWall = false;
  float lOpenAccum = 0.0f, rOpenAccum = 0.0f;
  float prevDist = 0.0f;
  bool leftLatch = false, rightLatch = false;
  int sensorTick = 0;

  while (true) {
    float traveled = fabsf(getDistanceMM());
    if (traveled >= targetDistanceMM - cfg.driveTolMM) break;
    if (millis() - start > 8000) break;

    sensorTick++;
    if (sensorTick >= 5) {
      sensorTick = 0;
      int16_t l45 = readLeft();
      int16_t fr  = readFront();
      int16_t r45 = readRight();
      if (fr >= 0 && fr < cfg.frontWallMM) { frontWall = true; break; }
      if (l45 >= 0 && l45 > cfg.sideOpenMM) {
        lOpenAccum += (traveled - prevDist);
        if (lOpenAccum >= 50.0f) leftLatch = true;
      } else lOpenAccum = 0.0f;
      if (r45 >= 0 && r45 > cfg.sideOpenMM) {
        rOpenAccum += (traveled - prevDist);
        if (rOpenAccum >= 50.0f) rightLatch = true;
      } else rOpenAccum = 0.0f;
    }
    prevDist = traveled;
    straightStep();
    delay(2);
  }
  stopMotors(); delay(100);
  leftOpen  = leftLatch;
  rightOpen = rightLatch;
  return frontWall;
}

// ============================================================
// MAZE CORE
// ============================================================
uint8_t headingToBit(uint8_t h) {
  switch (h) { case 0: return W_N; case 1: return W_E; case 2: return W_S; default: return W_W; }
}
uint8_t oppositeBit(uint8_t bit) {
  switch (bit) { case W_N: return W_S; case W_E: return W_W; case W_S: return W_N; default: return W_E; }
}
void setWall(uint8_t x, uint8_t y, uint8_t bit) {
  if (x >= MAZE_SIZE || y >= MAZE_SIZE) return;
  walls[y][x] |= bit;
  int nx = x, ny = y;
  switch (bit) {
    case W_N: ny = y - 1; break;
    case W_E: nx = x + 1; break;
    case W_S: ny = y + 1; break;
    case W_W: nx = x - 1; break;
  }
  if (nx >= 0 && nx < MAZE_SIZE && ny >= 0 && ny < MAZE_SIZE)
    walls[ny][nx] |= oppositeBit(bit);
}
bool hasWall(uint8_t x, uint8_t y, uint8_t bit) {
  if (x >= MAZE_SIZE || y >= MAZE_SIZE) return true;
  return (walls[y][x] & bit) != 0;
}

void mazeReset() {
  memset(walls, 0, sizeof(walls));
  memset(distMap, 0xFF, sizeof(distMap));
  gx = START_X; gy = START_Y; heading = 0;
  for (int i = 0; i < MAZE_SIZE; i++) {
    walls[0][i]            |= W_N;
    walls[MAZE_SIZE-1][i]  |= W_S;
    walls[i][0]            |= W_W;
    walls[i][MAZE_SIZE-1]  |= W_E;
  }
}

void floodFill() {
  for (int y = 0; y < MAZE_SIZE; y++)
    for (int x = 0; x < MAZE_SIZE; x++)
      distMap[y][x] = 0xFF;

  struct Cell { uint8_t x, y; };
  static Cell q[MAZE_SIZE * MAZE_SIZE];
  int head = 0, tail = 0;

  for (int i = 0; i < 4; i++) {
    uint8_t gx_ = GOAL_CELLS[i][0], gy_ = GOAL_CELLS[i][1];
    distMap[gy_][gx_] = 0;
    q[tail++] = { gx_, gy_ };
  }

  while (head < tail) {
    Cell c = q[head++];
    uint8_t d = distMap[c.y][c.x];
    uint8_t x = c.x, y = c.y;

    if (!(walls[y][x] & W_N) && y > 0 && distMap[y-1][x] == 0xFF) { distMap[y-1][x] = d + 1; q[tail++] = { x, (uint8_t)(y-1) }; }
    if (!(walls[y][x] & W_E) && x < MAZE_SIZE-1 && distMap[y][x+1] == 0xFF) { distMap[y][x+1] = d + 1; q[tail++] = { (uint8_t)(x+1), y }; }
    if (!(walls[y][x] & W_S) && y < MAZE_SIZE-1 && distMap[y+1][x] == 0xFF) { distMap[y+1][x] = d + 1; q[tail++] = { x, (uint8_t)(y+1) }; }
    if (!(walls[y][x] & W_W) && x > 0 && distMap[y][x-1] == 0xFF) { distMap[y][x-1] = d + 1; q[tail++] = { (uint8_t)(x-1), y }; }
  }
}

void applyScanToWalls(bool l, bool r, bool f) {
  uint8_t h = heading;
  uint8_t frontBit = headingToBit(h);
  uint8_t leftBit  = headingToBit((h + 3) & 3);
  uint8_t rightBit = headingToBit((h + 1) & 3);

  if (f) setWall(gx, gy, frontBit);
  if (!l) setWall(gx, gy, leftBit);
  if (!r) setWall(gx, gy, rightBit);
}

int8_t bestMove() {
  uint8_t best = 0xFF;
  int8_t bestDir = -1;

  int order[4];
  order[0] = heading;
  order[1] = (heading + 1) & 3;
  order[2] = (heading + 3) & 3;
  order[3] = (heading + 2) & 3;

  for (int i = 0; i < 4; i++) {
    int d = order[i];
    uint8_t bit = headingToBit(d);
    if (hasWall(gx, gy, bit)) continue;
    int nx = gx, ny = gy;
    if (d == 0) ny--; else if (d == 1) nx++; else if (d == 2) ny++; else nx--;
    if (nx < 0 || nx >= MAZE_SIZE || ny < 0 || ny >= MAZE_SIZE) continue;
    uint8_t dv = distMap[ny][nx];
    if (dv < best) { best = dv; bestDir = d; }
  }
  return bestDir;
}

void moveCell(uint8_t d) {
  int delta = ((int)d - (int)heading + 4) & 3;
  if (delta == 0) {
    // straight
  } else if (delta == 1) {
    turnRight90(); heading = (heading + 1) & 3;
  } else if (delta == 3) {
    turnLeft90(); heading = (heading + 3) & 3;
  } else {
    turn180(); heading = (heading + 2) & 3;
  }

  bool l = false, r = false, f = false;
  bool hitWall = moveOneCellScanning(l, r, f);
  applyScanToWalls(l, r, f);
  if (hitWall) return;
  if (d == 0) gy--; else if (d == 1) gx++; else if (d == 2) gy++; else gx--;
}

bool isGoal() {
  for (int i = 0; i < 4; i++)
    if (gx == GOAL_CELLS[i][0] && gy == GOAL_CELLS[i][1]) return true;
  return false;
}

// ============================================================
// STATE MACHINE
// ============================================================
enum RunState { ST_IDLE, ST_EXPLORE, ST_RETURN, ST_SPEEDRUN, ST_DONE };
RunState runState = ST_IDLE;

void startExplore() {
  mazeReset();
  floodFill();
  runState = ST_EXPLORE;
  exploring = true;
  testStraight = false;
  digitalWrite(MOTOR_STBY, HIGH);
  setRunningLED(true);
  Serial.println("EXPLORE START");
}

void stopAll() {
  exploring = false;
  testStraight = false;
  runState = ST_IDLE;
  stopMotors();
  digitalWrite(MOTOR_STBY, LOW);
  setRunningLED(false);
  Serial.println("STOP");
}

void exploreStep() {
  if (isGoal()) {
    Serial.println("GOAL REACHED (explore)");
    BTSerial.println("GOAL-EXPLORE");
    stopAll();
    return;
  }
  floodFill();
  int8_t d = bestMove();
  if (d < 0) { Serial.println("NO MOVE"); stopAll(); return; }
  Serial.print("Cell ("); Serial.print(gx); Serial.print(","); Serial.print(gy);
  Serial.print(") H="); Serial.print(heading); Serial.print(" move="); Serial.println(d);
  moveCell((uint8_t)d);
}

void speedRunStep() {
  if (isGoal()) {
    Serial.println("GOAL REACHED (speed run)");
    BTSerial.println("GOAL-SPEEDRUN");
    stopAll();
    return;
  }
  int8_t d = bestMove();
  if (d < 0) { Serial.println("NO MOVE"); stopAll(); return; }
  moveCell((uint8_t)d);
}

// ============================================================
// CONFIG + SERIAL COMMANDS
// ============================================================
void printFloat(Stream& s, float v, int decimals) {
  long mult = 1; for (int i = 0; i < decimals; i++) mult *= 10;
  long scaled = (long)(v * mult + (v >= 0 ? 0.5f : -0.5f));
  long whole = scaled / mult;
  long frac  = labs(scaled % mult);
  s.print(whole); s.print('.');
  long div = mult / 10;
  while (div > 0) { s.print(frac / div); frac %= div; div /= 10; }
}

void printMaze(Stream& s) {
  s.println();
  s.println("MAZE (walls: N/E/S/W):");
  for (int y = 0; y < MAZE_SIZE; y++) {
    for (int x = 0; x < MAZE_SIZE; x++) {
      uint8_t w = walls[y][x];
      s.print((w & W_N) ? 'N' : '.');
      s.print((w & W_E) ? 'E' : '.');
      s.print((w & W_S) ? 'S' : '.');
      s.print((w & W_W) ? 'W' : '.');
      s.print(' ');
    }
    s.println();
  }
  s.println("DIST:");
  for (int y = 0; y < MAZE_SIZE; y++) {
    for (int x = 0; x < MAZE_SIZE; x++) {
      uint8_t d = distMap[y][x];
      if (d == 0xFF) s.print(" --");
      else { if (d < 10) s.print(' '); s.print(d); }
      s.print(' ');
    }
    s.println();
  }
}

void printConfig() {
  Serial.println("---- CONFIG ----");
  Serial.print("DP=");  Serial.println(cfg.drivePWM);
  Serial.print("TP=");  Serial.println(cfg.turnPWM);
  Serial.print("T90="); Serial.println(cfg.turn90Ticks);
  Serial.print("T180=");Serial.println(cfg.turn180Ticks);
  Serial.print("MMPT=");printFloat(Serial, cfg.mmPerTick, 6); Serial.println();
  Serial.print("CELL=");printFloat(Serial, CELL_MM, 1); Serial.println();
  Serial.print("FW=");  printFloat(Serial, cfg.frontWallMM, 1); Serial.println();
  Serial.print("SO=");  printFloat(Serial, cfg.sideOpenMM, 1); Serial.println();
  Serial.println("----------------");
}

bool setConfig(const String& name, float v) {
  if (name == "DP")   { cfg.drivePWM = (int)v; return true; }
  if (name == "TP")   { cfg.turnPWM  = (int)v; return true; }
  if (name == "T90")  { cfg.turn90Ticks = (long)v; return true; }
  if (name == "T180") { cfg.turn180Ticks = (long)v; return true; }
  if (name == "MMPT") { cfg.mmPerTick = v; return true; }
  if (name == "FW")   { cfg.frontWallMM = v; return true; }
  if (name == "SO")   { cfg.sideOpenMM = v; return true; }
  if (name == "TOL")  { cfg.driveTolMM = v; return true; }
  return false;
}

void printHelp() {
  Serial.println("=== Commands ===");
  Serial.println("  M       explore with flood fill");
  Serial.println("  S       stop");
  Serial.println("  F B     raw forward/backward");
  Serial.println("  Q E Z   turn 90L / 90R / 180");
  Serial.println("  R       reset encoders");
  Serial.println("  C       clear maze + flood");
  Serial.println("  ?       print config");
  Serial.println("  P       print maze + distances");
  Serial.println("  D       print robot cell/heading");
  Serial.println("  V<NAME>=<VALUE>");
}

void processCommand(String line) {
  line.trim(); if (!line.length()) return;
  char c = line[0]; if (c >= 'a' && c <= 'z') c -= 32;

  if (c == '?') { printConfig(); ledOkPulse(120); return; }
  if (c == 'H') { printHelp();   ledOkPulse(120); return; }
  if (c == 'M') { startExplore(); ledOkPulse(200); return; }
  if (c == 'S') { stopAll();      ledOkPulse(100); return; }
  if (c == 'R') { resetEncoders(); Serial.println("ENC RESET"); ledOkPulse(100); return; }
  if (c == 'C') { mazeReset(); floodFill(); Serial.println("MAZE RESET"); ledOkPulse(100); return; }
  if (c == 'P') { printMaze(Serial); printMaze(BTSerial); ledOkPulse(120); return; }
  if (c == 'D') {
    Serial.print("Robot at ("); Serial.print(gx); Serial.print(","); Serial.print(gy);
    Serial.print(") H="); Serial.println(heading);
    ledOkPulse(120); return;
  }
  if (c == 'Q') { stopMotors(); delay(80); turnLeft90();  ledOkPulse(200); return; }
  if (c == 'E') { stopMotors(); delay(80); turnRight90(); ledOkPulse(200); return; }
  if (c == 'Z') { stopMotors(); delay(80); turn180();     ledOkPulse(200); return; }
  if (c == 'F') { driveForwardLR(cfg.drivePWM, cfg.drivePWM); return; }
  if (c == 'B') { driveBackwardLR(cfg.drivePWM, cfg.drivePWM); return; }
  if (c == 'V') {
    int eq = line.indexOf('=');
    if (eq < 2) { Serial.println("ERR"); return; }
    String name = line.substring(1, eq); name.trim(); name.toUpperCase();
    float v = line.substring(eq + 1).toFloat();
    if (setConfig(name, v)) {
      Serial.print("OK "); Serial.print(name); Serial.print("="); printFloat(Serial, v, 4); Serial.println();
      ledOkPulse(150);
    } else { Serial.println("ERR unknown"); ledBadPulse(300); }
    return;
  }
}

// ============================================================
// BUTTONS
// ============================================================
void checkButtons() {
  unsigned long now = millis();
  bool s = digitalRead(BTN_START);
  if (lastBtnStartState == HIGH && s == LOW && (now - lastBtnStart > 300)) {
    lastBtnStart = now;
    if (runState == ST_IDLE) { startExplore(); ledOkPulse(200); }
  }
  lastBtnStartState = s;
  bool t = digitalRead(BTN_STOP);
  if (lastBtnStopState == HIGH && t == LOW && (now - lastBtnStop > 300)) {
    lastBtnStop = now;
    stopAll(); ledBadPulse(300);
  }
  lastBtnStopState = t;
}

// ============================================================
// SETUP / LOOP
// ============================================================
unsigned long lastStream = 0, lastGyroRead = 0, lastEncUpdate = 0;
String rxBuf = "";

void setup() {
  Serial.begin(115200);
  unsigned long t0 = millis();
  while (!Serial && millis() - t0 < 2000) delay(10);
  Serial.println("\n=== MICROMOUSE FLOOD FILL ===");

  ledsInit(); ledBothPulse(300);
  pinMode(BTN_START, INPUT_PULLUP);
  pinMode(BTN_STOP,  INPUT_PULLUP);

  BTSerial.begin(9600); delay(100);
  BTSerial.println("MOUSE-BOOT");

  initTof();
  motorsInit();
  encodersInit();

  mpuReady = mpuInit();
  if (mpuReady) { mpuCalibrateGyro(); BTSerial.println("MPU-OK"); }
  else          { Serial.println("MPU NOT found"); BTSerial.println("MPU-MISSING"); }

  mazeReset();
  floodFill();
  printConfig();
  setRunningLED(false);
  Serial.println("Ready. Send M to explore, P to dump maze.");
  BTSerial.println("READY");
}

void loop() {
  checkButtons();

  if (millis() - lastEncUpdate >= 1) {
    lastEncUpdate = millis();
    updateEncoderCounts();
  }

  while (BTSerial.available()) {
    char ch = BTSerial.read();
    if (ch == '\n' || ch == '\r') { if (rxBuf.length()) { processCommand(rxBuf); rxBuf = ""; } }
    else { rxBuf += ch; if (rxBuf.length() > 64) rxBuf = ""; }
  }
  while (Serial.available()) {
    char ch = Serial.read();
    if (ch == '\n' || ch == '\r') { if (rxBuf.length()) { processCommand(rxBuf); rxBuf = ""; } }
    else { rxBuf += ch; if (rxBuf.length() > 64) rxBuf = ""; }
  }

  if (mpuReady && millis() - lastGyroRead >= 5) {
    lastGyroRead = millis();
    updateGyro();
  }

  if (runState == ST_EXPLORE) {
    exploreStep();
  } else if (runState == ST_SPEEDRUN) {
    speedRunStep();
  } else if (testStraight) {
    if (targetDistanceMM > 0.0f) {
      float traveled = fabsf(getDistanceMM());
      if (traveled >= targetDistanceMM - cfg.driveTolMM) {
        stopMotors(); testStraight = false; setRunningLED(false);
        Serial.println("DONE");
      }
    }
    if (testStraight) straightStep();
  }

  if (millis() - lastStream >= (unsigned long)cfg.streamIntervalMS) {
    lastStream = millis();
    updateEncoderCounts();
    float d = getDistanceMM();
    float a = getAngleDeg();
    Serial.print("ST X="); Serial.print(gx);
    Serial.print(" Y=");   Serial.print(gy);
    Serial.print(" H=");   Serial.print(heading);
    Serial.print(" D=");   printFloat(Serial, d, 2);
    Serial.print(" A=");   printFloat(Serial, a, 3);
    Serial.print(" dist=");
    uint8_t dv = distMap[gy][gx];
    if (dv == 0xFF) Serial.print("--"); else Serial.print(dv);
    Serial.println();
  }

  delay(cfg.loopDelayMS);
}