#include <Wire.h>
#include <LiquidCrystal_I2C.h>
#include <IRremote.hpp>
#include <Servo.h>
#include <util/atomic.h>

LiquidCrystal_I2C lcd(0x27, 16, 2);
Servo lockServo;


const byte BUTTONS[] = {2, 3, 4, 5};
const byte IR_PIN = 6;
const byte TRIG_PIN = 7;
const byte ECHO_PIN = 8;
const byte SERVO_PIN = 9;

const byte LED_PINS[] = {A2, A3, 10};
const byte LED_P[] = {A2, A3, A2, 10};
const byte LED_N[] = {A3, A2, 10, A2};

const char* COLORS[] = {"RED", "GRN", "BLU", "YEL"};

const byte IR_DIGITS[] = {
  0x16, 0x0C, 0x18, 0x5E, 0x08,
  0x1C, 0x5A, 0x42, 0x52, 0x4A
};

const byte IR_UP = 0x40, IR_DOWN = 0x19;
const byte IR_LEFT = 0x07, IR_RIGHT = 0x09;

byte REWARDS[4];

const byte CODE_LENGTH = 4;
const byte SIMON_LENGTH = 5;
const byte MAX_HISTORY = 10;
const byte MAX_ATTEMPTS = 15;
const unsigned long GAME_TIME = 12UL * 60 * 1000;
const unsigned long INTRO_TIME = 3000;
const byte SAMPLE_COUNT = 5;

const unsigned long DEBOUNCE = 35;
const unsigned long REWARD_TIME = 6000;
const unsigned long SIM_ON_TIME = 600;
const unsigned long SIM_OFF_TIME = 450;
const unsigned long ROUND_GAP = 2000;
const unsigned long PING_INTERVAL = 80;
const unsigned long ECHO_TIMEOUT = 25000;
const unsigned long HOLD_TIME = 2000;
const unsigned long RESPONSE_TARGET = 100;

float targetDistance = 0.0;
const float TOLERANCE = 3.0;

enum State {
  COLOR, SIMON, NUMBER, DISTANCE,
  FINAL_CODE, WON, REWARD, LOST, READY, RULES
};

enum SimonPhase {
  SIM_WAIT, SIM_COUNTDOWN, SIM_ON,
  SIM_OFF, SIM_INPUT, SIM_NEXT, SIM_WRONG
};

enum SensorPhase {
  SENSOR_IDLE, SENSOR_TRIGGER, SENSOR_ECHO
};

State state = READY, nextState = COLOR;
State rulesGame = COLOR;
byte introPage = 0;
unsigned long introAt, gameAt;
bool gameRunning = false, timeLost = false;
SimonPhase simPhase = SIM_WAIT;
SensorPhase sensorPhase = SENSOR_IDLE;

const char* STATE_NAMES[] = {
  "COLOR", "SIMON", "NUMBER", "DISTANCE",
  "FINAL_CODE", "WON", "REWARD", "LOST", "READY", "RULES"
};

unsigned long now, rewardAt, simAt;
unsigned long ledAt, ledDuration;
unsigned long pingAt, triggerAt, holdAt;

unsigned long lastResponse = 0;
unsigned long maxResponse = 0;
unsigned long buttonAt = 0;

bool responseMeasured = false;
bool buttonPending = false;

byte secret[4], guess[4], count = 0;
byte sequence[5], simLen = 1, simIndex = 0;
byte countdown = 3;

int activeLed = -1;
bool stable[4], raw[4];
unsigned long changed[4];

struct Attempt {
  byte values[4];
  byte exact;
  byte near;
};

Attempt history[MAX_HISTORY];

byte historyCount = 0, historyStart = 0;
unsigned long totalAttempts = 0;
int historyView = -1;
bool showingResult = false;

float distances[SAMPLE_COUNT];
byte samples = 0, sampleIndex = 0;
bool holdingDistance = false;

volatile unsigned long echoRise = 0;
volatile unsigned long echoWidth = 0;
volatile bool echoArmed = false;
volatile bool echoStarted = false;
volatile bool echoReady = false;

void enter(State newState);
void winGame(byte gameIndex, State followingState);
void startCountdown();
void startGame();
void showRules(State game);
void loseGame(bool timeout);

