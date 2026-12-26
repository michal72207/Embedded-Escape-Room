// Simon

void showSimonRound() {
  char text[17];

  snprintf(text, sizeof(text),
           "Simon Round %u/5", simLen);

  line(0, text);
}

void showCountdown() {
  char text[17];

  showSimonRound();

  snprintf(text, sizeof(text),
           "Starting in %u...", countdown);

  line(1, text);
}

void startCountdown() {
  offLeds();

  simIndex = 0;
  countdown = 3;
  simPhase = SIM_COUNTDOWN;

  showCountdown();
  simAt = millis();
}

void startSequence() {
  offLeds();
  simIndex = 0;

  showSimonRound();
  line(1, "Watch the lights");

  light(sequence[0], SIM_ON_TIME);

  simPhase = SIM_ON;
  simAt = millis();
}

void simon(int button, int digit) {
  char text[17];

  switch (simPhase) {
    case SIM_WAIT:
      if (digit == 0) startCountdown();
      break;

    case SIM_COUNTDOWN:
      if (now - simAt >= 1000) {
        if (countdown > 1) {
          countdown--;
          showCountdown();
          simAt = millis();
        } else {
          startSequence();
        }
      }
      break;

    case SIM_ON:
      if (now - simAt >= SIM_ON_TIME) {
        offLeds();

        simPhase = SIM_OFF;
        simAt = millis();
      }
      break;

    case SIM_OFF:
      if (now - simAt >= SIM_OFF_TIME) {
        simIndex++;

        if (simIndex >= simLen) {
          simIndex = 0;
          simPhase = SIM_INPUT;

          line(0, "YOUR TURN!");

          snprintf(text, sizeof(text),
                   "Entered: 0/%u", simLen);

          line(1, text);
        } else {
          light(sequence[simIndex], SIM_ON_TIME);

          simPhase = SIM_ON;
          simAt = millis();
        }
      }
      break;

    case SIM_INPUT:
      if (button >= 0) {
        light(button, 250);
        measureResponse();

        if (button != sequence[simIndex]) {
          line(0, "Wrong color!");
          line(1, "Try again");

          simPhase = SIM_WRONG;
          simAt = millis();
        } else {
          simIndex++;

          snprintf(text, sizeof(text),
                   "Entered: %u/%u", simIndex, simLen);

          line(1, text);

          if (simIndex == simLen) {
            line(0, "Great job!");

            line(1, simLen == SIMON_LENGTH ?
                    "Game completed!" : "Next round...");

            simPhase = SIM_NEXT;
            simAt = millis();
          }
        }
      }
      break;

    case SIM_NEXT:
      if (now - simAt >= ROUND_GAP) {
        if (simLen == SIMON_LENGTH) {
          winGame(1, NUMBER);
        } else {
          simLen++;
          startSequence();
        }
      }
      break;

    case SIM_WRONG:
      if (now - simAt >= ROUND_GAP) {
        simLen = 1;
        startSequence();
      }
      break;
  }
}

