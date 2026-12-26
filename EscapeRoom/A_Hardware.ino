// Hardware interface

void line(byte row, const char* text) {
  lcd.setCursor(0, row);

  byte n = 0;

  while (*text && n < 16) {
    lcd.print(*text++);
    n++;
  }

  while (n++ < 16) lcd.print(' ');
}

void offLeds() {
  for (byte i = 0; i < 3; i++) {
    pinMode(LED_PINS[i], INPUT);
    digitalWrite(LED_PINS[i], LOW);
  }

  activeLed = -1;
}

void light(byte index, unsigned long duration) {
  if (index >= 4) return;

  offLeds();

  digitalWrite(LED_N[index], LOW);
  pinMode(LED_N[index], OUTPUT);
  digitalWrite(LED_P[index], HIGH);
  pinMode(LED_P[index], OUTPUT);

  activeLed = index;
  ledAt = millis();
  ledDuration = duration;
}

void updateLeds() {
  if (activeLed >= 0 &&
      millis() - ledAt >= ledDuration)
    offLeds();
}

void lockDoor(bool open) {
  lockServo.write(open ? 90 : 0);
}

int readButton() {
  int event = -1;

  for (byte i = 0; i < 4; i++) {
    bool value = digitalRead(BUTTONS[i]) == LOW;

    if (value != raw[i]) {
      raw[i] = value;
      changed[i] = now;
    }

    if (value != stable[i] &&
        now - changed[i] >= DEBOUNCE) {
      stable[i] = value;

      if (value) {
        event = i;
        buttonAt = changed[i];
        buttonPending = true;
      }
    }
  }

  return event;
}

void measureResponse() {
  if (!buttonPending) return;

  lastResponse = millis() - buttonAt;

  if (lastResponse > maxResponse)
    maxResponse = lastResponse;

  responseMeasured = true;
  buttonPending = false;
}

