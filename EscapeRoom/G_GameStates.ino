// Game states

void enter(State newState) {
  stopSensor();
  offLeds();

  state = newState;
  count = 0;
  holdingDistance = false;
  holdAt = 0;
  buttonPending = false;

  Serial.print(F("STATE: "));
  Serial.println(STATE_NAMES[state]);

  if (state != WON) lockDoor(false);

  switch (state) {
    case READY:
      gameRunning = false;
      introPage = 0;
      line(0, "ESCAPE ROOM");
      line(1, "You have 12 min");
      introAt = millis();
      break;

    case LOST:
      gameRunning = false;
      line(0, timeLost ? "TIME'S UP!" : "NO MORE TRIES!");
      line(1, "Press 0 to retry");
      break;

    case RULES:
      introPage = 0;
      line(0, rulesGame == COLOR ? "COLOR MASTERMIND" : "NUMBER MASTERMND");
      line(1, "15 attempts max");
      introAt = millis();
      break;

    case COLOR:
      resetHistory();

      for (byte i = 0; i < CODE_LENGTH; i++)
        secret[i] = random(4);

      showGuess();
      break;

    case SIMON:
      for (byte i = 0; i < SIMON_LENGTH; i++)
        sequence[i] = random(4);

      simLen = 1;
      simIndex = 0;
      simPhase = SIM_WAIT;

      showSimonRound();
      line(1, "Press 0 to start");
      break;

    case NUMBER:
      resetHistory();

      for (byte i = 0; i < CODE_LENGTH; i++)
        secret[i] = random(10);

      showGuess();
      break;

    case DISTANCE:
      samples = sampleIndex = 0;
      pingAt = millis();

      {
        byte a, b;
        do {
          a = random(1, 7);
          b = random(1, 7);
        } while (a * b < 6);

        targetDistance = a * b;
        char question[17];
        snprintf(question, sizeof(question), "%u x %u = ? cm",
                 (unsigned int)a, (unsigned int)b);
        line(0, question);
      }
      line(1, "Hold for 2 sec");
      break;

    case FINAL_CODE:
      showGuess();
      break;

    case WON:
      gameRunning = false;
      lockDoor(true);

      line(0, "YOU ESCAPED!");
      line(1, "Lock opened");

      Serial.println(F("ESCAPE COMPLETED"));
      break;

    default:
      break;
  }
}

void startGame() {
  for (byte i = 0; i < CODE_LENGTH; i++) REWARDS[i] = random(10);
  gameAt = millis();
  gameRunning = true;
  showRules(COLOR);
}

void showRules(State game) {
  rulesGame = game;
  enter(RULES);
}

void loseGame(bool timeout) {
  timeLost = timeout;
  enter(LOST);
}

void winGame(byte gameIndex, State followingState) {
  stopSensor();
  offLeds();

  char text[17];

  snprintf(text, sizeof(text),
           "Your digit: %u", REWARDS[gameIndex]);

  line(0, "Game completed!");
  line(1, text);

  Serial.println(text);

  nextState = followingState;
  state = REWARD;
  rewardAt = millis();
}

void finalCode(int digit) {
  if (digit < 0 || digit > 9) return;

  if (count >= CODE_LENGTH) count = 0;

  guess[count++] = digit;
  showGuess();

  if (count == CODE_LENGTH) {
    if (memcmp(guess, REWARDS, CODE_LENGTH) == 0) {
      enter(WON);
    } else {
      count = 0;

      lockDoor(false);

      line(0, "Wrong code: retry");
      showValues(guess, count);

      Serial.println(F("Incorrect final code"));
    }
  }
}

