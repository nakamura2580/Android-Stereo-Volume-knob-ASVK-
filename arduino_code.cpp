const int STEPS_PER_CLICK = 4;   
const int MAX_QUEUE = 3;

volatile int steps = 0;
volatile int count = 0;
volatile byte last = 3;

void turned() {
  const int8_t table[16] = {0,-1,1,0, 1,0,0,-1, -1,0,0,1, 0,1,-1,0};
  byte now = (digitalRead(2) << 1) | digitalRead(3);
  count += table[(last << 2) | now];
  last = now;

  if (count >= STEPS_PER_CLICK)  { if (steps < MAX_QUEUE) steps++;  count = 0; }
  if (count <= -STEPS_PER_CLICK) { if (steps > -MAX_QUEUE) steps--; count = 0; }
}

void press(int pin) {
  pinMode(pin, OUTPUT);
  digitalWrite(pin, LOW);
  delay(200);
  pinMode(pin, INPUT);
  delay(100);
}

void setup() {
  pinMode(2, INPUT_PULLUP);
  pinMode(3, INPUT_PULLUP);
  pinMode(4, INPUT_PULLUP);
  last = (digitalRead(2) << 1) | digitalRead(3);
  attachInterrupt(digitalPinToInterrupt(2), turned, CHANGE);
  attachInterrupt(digitalPinToInterrupt(3), turned, CHANGE);
}

void loop() {
  if (steps > 0)      { press(8); noInterrupts(); steps--; interrupts(); }
  else if (steps < 0) { press(9); noInterrupts(); steps++; interrupts(); }
  else if (digitalRead(4) == LOW) {
    press(10);
    while (digitalRead(4) == LOW) {}
  }
}
