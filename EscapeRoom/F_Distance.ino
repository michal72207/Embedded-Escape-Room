// Distance game

void distanceError(const char* message) {
  stopSensor();

  samples = sampleIndex = 0;
  holdingDistance = false;
  holdAt = 0;

  lockDoor(false);

  line(1, message);
  Serial.println(message);
}

float medianDistance() {
  float sorted[SAMPLE_COUNT];

  memcpy(sorted, distances, sizeof(sorted));

  for (byte i = 1; i < SAMPLE_COUNT; i++) {
    float value = sorted[i];
    int j = i - 1;

    while (j >= 0 && sorted[j] > value) {
      sorted[j + 1] = sorted[j];
      j--;
    }

    sorted[j + 1] = value;
  }

  return sorted[SAMPLE_COUNT / 2];
}

void processDistance(float d) {
  if (d < 2 || d > 400) {
    distanceError("Invalid distance");
    return;
  }

  distances[sampleIndex] = d;
  sampleIndex = (sampleIndex + 1) % SAMPLE_COUNT;

  if (samples < SAMPLE_COUNT) samples++;
  if (samples < SAMPLE_COUNT) return;

  float distance = medianDistance();

  char text[17];

  if (abs(distance - targetDistance) <= TOLERANCE) {
    if (!holdingDistance) {
      holdingDistance = true;
      holdAt = millis();
    }

    unsigned long held = millis() - holdAt;

    if (held >= HOLD_TIME) {
      winGame(3, FINAL_CODE);
      return;
    }

    snprintf(text, sizeof(text),
             "%dcm Hold:%lu/2s",
             (int)distance, held / 1000);
  } else {
    holdingDistance = false;
    holdAt = 0;

    snprintf(text, sizeof(text),
             "Distance: %d cm", (int)distance);
  }

  line(1, text);
}

void distanceGame() {
  unsigned long us = micros();
  unsigned long width;

  switch (sensorPhase) {
    case SENSOR_IDLE:
      if (now - pingAt >= PING_INTERVAL) {
        pingAt = now;

        if (digitalRead(ECHO_PIN) == HIGH) {
          distanceError("Echo stuck HIGH");
          return;
        }

        digitalWrite(TRIG_PIN, HIGH);

        triggerAt = micros();
        sensorPhase = SENSOR_TRIGGER;
      }
      break;

    case SENSOR_TRIGGER:
      if (us - triggerAt >= 12) {
        armEcho();

        digitalWrite(TRIG_PIN, LOW);

        triggerAt = micros();
        sensorPhase = SENSOR_ECHO;
      }
      break;

    case SENSOR_ECHO:
      if (readEcho(width)) {
        sensorPhase = SENSOR_IDLE;

        if (width > ECHO_TIMEOUT)
          distanceError("Echo timeout");
        else
          processDistance(width * 0.01715);

      } else if (us - triggerAt >= ECHO_TIMEOUT) {
        distanceError("No echo: retry");
      }
      break;
  }
}

