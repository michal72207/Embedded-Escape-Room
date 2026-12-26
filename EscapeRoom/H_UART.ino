// UART commands

void printResponse() {
  if (!responseMeasured) {
    Serial.println(F("No button measurement yet"));
    return;
  }

  Serial.print(F("Last response: "));
  Serial.print(lastResponse);
  Serial.println(F(" ms"));

  Serial.print(F("Max response: "));
  Serial.print(maxResponse);
  Serial.println(F(" ms"));

  Serial.print(F("Target: "));
  Serial.print(RESPONSE_TARGET);
  Serial.println(F(" ms"));

  Serial.println(maxResponse <= RESPONSE_TARGET ?
                 F("PASS") : F("FAIL"));
}

void handleSerial() {
  if (!Serial.available()) return;

  char command = Serial.read();

  switch (command) {
    case 'R':
    case 'r':
      lastResponse = maxResponse = 0;
      responseMeasured = false;
      enter(READY);
      break;

    case '?':
      Serial.print(F("Current state: "));
      Serial.println(STATE_NAMES[state]);
      break;

    case 'T':
    case 't':
      printResponse();
      break;

    case 'L':
    case 'l':
      if (gameRunning) {
        unsigned long elapsed = millis() - gameAt;
        unsigned long left = elapsed >= GAME_TIME ? 0 : (GAME_TIME - elapsed + 999) / 1000;
        Serial.print(F("Time left: "));
        Serial.print(left / 60);
        Serial.print(':');
        if (left % 60 < 10) Serial.print('0');
        Serial.println(left % 60);
      } else Serial.println(F("No active game"));
      break;

    case '0':
      if ((state == READY && introPage == 1) || state == LOST) startGame();
      else if (state == SIMON && simPhase == SIM_WAIT)
        startCountdown();
      break;

    case 'U':
    case 'u':
      if (state == COLOR || state == NUMBER)
        browseHistory(-1);
      break;

    case 'D':
    case 'd':
      if (state == COLOR || state == NUMBER)
        browseHistory(1);
      break;

    case '\n':
    case '\r':
      break;

    default:
      Serial.println(F("Invalid command"));
      break;
  }
}

