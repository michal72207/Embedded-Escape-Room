void setup() {
  Serial.begin(9600);

  for (byte i = 0; i < 4; i++) {
    pinMode(BUTTONS[i], INPUT_PULLUP);

    raw[i] = digitalRead(BUTTONS[i]) == LOW;
    stable[i] = raw[i];
  }

  offLeds();
  initSensor();

  lcd.init();
  lcd.backlight();

  IrReceiver.begin(IR_PIN, DISABLE_LED_FEEDBACK);

  lockServo.attach(SERVO_PIN);
  lockDoor(false);

  randomSeed(micros() ^ analogRead(A0));

  now = millis();
  enter(READY);
}

void loop() {
  now = millis();

  if (state == DISTANCE &&
      sensorPhase == SENSOR_TRIGGER) {
    distanceGame();
    return;
  }

  if (gameRunning && now - gameAt >= GAME_TIME) loseGame(true);

  handleSerial();

  now = millis();
  buttonPending = false;

  int button = readButton();

  updateLeds();

  if (state == COLOR && button >= 0) {
    light(button, 400);
    measureResponse();
  }

  int digit = readRemote();

  now = millis();

  if (gameRunning && now - gameAt >= GAME_TIME) {
    loseGame(true);
    return;
  }

  switch (state) {
    case READY:
      if (introPage == 0 && now - introAt >= INTRO_TIME) {
        introPage = 1;
        line(0, "Ready to play?");
        line(1, "Press 0 to start");
      } else if (introPage == 1 && digit == 0) startGame();
      break;

    case LOST:
      if (digit == 0) startGame();
      break;

    case RULES:
      if (now - introAt >= INTRO_TIME) {
        if (introPage == 0) {
          introPage = 1;
          line(0, "Last 10 saved");
          line(1, "Use arrows");
          introAt = millis();
        } else enter(rulesGame);
      }
      break;
    case COLOR:
      mastermind(button);
      break;

    case SIMON:
      simon(button, digit);
      break;

    case NUMBER:
      mastermind(digit);
      break;

    case DISTANCE:
      distanceGame();
      break;

    case FINAL_CODE:
      finalCode(digit);
      break;

    case REWARD:
      if (now - rewardAt >= REWARD_TIME) {
        if (nextState == NUMBER) showRules(NUMBER);
        else enter(nextState);
      }
      break;

    case WON:
      break;
  }
}