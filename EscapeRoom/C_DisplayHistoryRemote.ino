// Guess display and history

void showValues(const byte* values, byte length) {
  char text[17] = "";

  if (state == COLOR) {
    for (byte i = 0; i < CODE_LENGTH; i++) {
      strcat(text, i < length ?
             COLORS[values[i]] : "___");

      if (i < CODE_LENGTH - 1)
        strcat(text, " ");
    }
  } else {
    for (byte i = 0; i < CODE_LENGTH; i++)
      text[i] = i < length ?
                '0' + values[i] : '_';

    text[CODE_LENGTH] = '\0';
  }

  line(1, text);
}

void showGuess() {
  if (state == COLOR)
    line(0, "Guess the colors");
  else if (state == FINAL_CODE)
    line(0, "Enter final code");
  else
    line(0, "Guess the number");

  showValues(guess, count);
}

void resetHistory() {
  historyCount = historyStart = 0;
  totalAttempts = 0;
  historyView = -1;
  showingResult = false;
}

void saveAttempt(byte exact, byte near) {
  byte index;

  if (historyCount < MAX_HISTORY) {
    index = (historyStart + historyCount) % MAX_HISTORY;
    historyCount++;
  } else {
    index = historyStart;
    historyStart = (historyStart + 1) % MAX_HISTORY;
  }

  memcpy(history[index].values, guess, CODE_LENGTH);

  history[index].exact = exact;
  history[index].near = near;

  totalAttempts++;
  historyView = -1;
}

void showHistory() {
  if (historyView < 0 ||
      historyView >= historyCount) return;

  byte index = (historyStart + historyView) % MAX_HISTORY;
  Attempt &a = history[index];

  char text[17];

  snprintf(text, sizeof(text), "#%lu E:%u N:%u",
           totalAttempts - historyCount + historyView + 1,
           a.exact, a.near);

  line(0, text);
  showValues(a.values, CODE_LENGTH);
}

void browseHistory(int direction) {
  if (!historyCount) return;

  if (direction < 0) {
    if (historyView == -1)
      historyView = historyCount - 1;
    else if (historyView > 0)
      historyView--;
  } else {
    if (historyView >= 0) historyView++;

    if (historyView >= historyCount ||
        historyView == -1) {
      historyView = -1;
      showingResult = false;
      showGuess();
      return;
    }
  }

  showHistory();
}

int readRemote() {
  if (!IrReceiver.decode()) return -1;

  uint16_t command = IrReceiver.decodedIRData.command;

  bool repeat = IrReceiver.decodedIRData.flags &
                IRDATA_FLAGS_IS_REPEAT;

  bool valid = IrReceiver.decodedIRData.protocol != UNKNOWN;

  IrReceiver.resume();

  if (repeat || !valid) return -1;

  Serial.print(F("IR: 0x"));
  Serial.println(command, HEX);

  if (state == COLOR || state == NUMBER) {
    if (command == IR_UP || command == IR_LEFT) {
      browseHistory(-1);
      return -1;
    }

    if (command == IR_DOWN || command == IR_RIGHT) {
      browseHistory(1);
      return -1;
    }
  }

  for (byte i = 0; i < 10; i++)
    if (command == IR_DIGITS[i]) return i;

  return -1;
}

