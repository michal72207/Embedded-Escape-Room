// Echo interrupt on D8 (PB0)

ISR(PCINT0_vect) {
  if (!echoArmed) return;

  unsigned long t = micros();

  if (PINB & _BV(PB0)) {
    echoRise = t;
    echoStarted = true;
  } else if (echoStarted) {
    echoWidth = t - echoRise;
    echoReady = true;
    echoArmed = false;
    echoStarted = false;
  }
}

void initSensor() {
  pinMode(TRIG_PIN, OUTPUT);
  pinMode(ECHO_PIN, INPUT);

  digitalWrite(TRIG_PIN, LOW);

  ATOMIC_BLOCK(ATOMIC_RESTORESTATE) {
    PCMSK0 |= _BV(PCINT0);
    PCIFR = _BV(PCIF0);
    PCICR |= _BV(PCIE0);
  }
}

void stopSensor() {
  digitalWrite(TRIG_PIN, LOW);

  ATOMIC_BLOCK(ATOMIC_RESTORESTATE) {
    echoArmed = false;
    echoStarted = false;
    echoReady = false;
  }

  sensorPhase = SENSOR_IDLE;
}

void armEcho() {
  ATOMIC_BLOCK(ATOMIC_RESTORESTATE) {
    echoStarted = false;
    echoReady = false;
    echoArmed = true;
  }
}

bool readEcho(unsigned long &width) {
  bool ready;

  ATOMIC_BLOCK(ATOMIC_RESTORESTATE) {
    ready = echoReady;

    if (ready) {
      width = echoWidth;
      echoReady = false;
    }
  }

  return ready;
}

