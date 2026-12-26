// Mastermind

void mastermind(int value) {
  if (value < 0 || value > 9) return;
  if (state == COLOR && value > 3) return;

  if (historyView != -1 || showingResult) {
    historyView = -1;
    showingResult = false;
    showGuess();
  }

  if (count >= CODE_LENGTH) count = 0;

  guess[count++] = value;
  showValues(guess, count);

  if (count < CODE_LENGTH) return;

  byte exact = 0, near = 0;
  byte a[10] = {0}, b[10] = {0};

  for (byte i = 0; i < CODE_LENGTH; i++) {
    if (secret[i] == guess[i]) {
      exact++;
    } else {
      a[secret[i]]++;
      b[guess[i]]++;
    }
  }

  for (byte i = 0; i < 10; i++)
    near += min(a[i], b[i]);

  saveAttempt(exact, near);

  Serial.print(F("Attempt "));
  Serial.print(totalAttempts);
  Serial.print(F(" Exact: "));
  Serial.print(exact);
  Serial.print(F(" Near: "));
  Serial.println(near);

  if (exact == CODE_LENGTH) {
    if (state == COLOR)
      winGame(0, SIMON);
    else
      winGame(2, DISTANCE);

    return;
  }

  if (totalAttempts >= MAX_ATTEMPTS) {
    loseGame(false);
    return;
  }

  char text[17];

  snprintf(text, sizeof(text),
           "Exact:%u Near:%u", exact, near);

  line(0, text);
  snprintf(text, sizeof(text), "Tries left: %u", (unsigned)(MAX_ATTEMPTS - totalAttempts));
  line(1, text);

  count = 0;
  showingResult = true;
}

