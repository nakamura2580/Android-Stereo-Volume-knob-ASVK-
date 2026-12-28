# Android Stereo Volume Knob (ASVK)

An open-source physical volume knob for aftermarket Android car stereos that only have touch controls. It plugs into the stereo's steering wheel control (SWC) input, so no app or stereo modification is needed.

**Features**

- Turn right for volume up, left for volume down
- Push to mute
- Uses the stereo's built-in SWC learning menu
- Built from cheap or salvaged parts

**BStatus**

| Version | State |
|---|---|
| Arduino Uno | Working in a car. The debounce code below was added afterwards to fix volume jumps |
| ATtiny85 | Planned, not yet tested |

**How it works**

The stereo tells SWC buttons apart by the resistance between `KEY1` and ground. The microcontroller reads a rotary encoder and briefly grounds a different resistor for each direction, which looks like a button press.

**Parts**

- Arduino Uno (or ATtiny85 DIP)
- Rotary encoder with push button (salvaged from an old radio)
- Resistors: 1.8 kΩ, 3.6 kΩ, 11.3 kΩ
- USB cable for 5 V power
- Optional: two 0.1 µF capacitors for extra debouncing
- **PS: any combination of resistors works as long as the three are completely different**

**Before you start**

- Your stereo needs a `KEY1`/`SWC` wire and a steering wheel learning menu.
- Measure `KEY1` to ground with the stereo on. It must be **5 V or less** (3.16 V on the test stereo).
- Disconnect power while wiring. **Never connect 12 V to the circuit.**

**Wiring (Arduino Uno)**

| From | To |
|-------------------------|--------------------|
| Encoder middle terminal | GND                |
| Encoder outer terminals | Pins 2 and 3       |
| Button terminals        | Pin 4 and GND      |
| Pin 8, through 1.8 kΩ   | KEY1 (volume up)   |
| Pin 9, through 3.6 kΩ   | KEY1 (volume down) |
| Pin 10, through 11.3 kΩ | KEY1 (mute)        |
| Uno GND                 | Stereo GND         |

## Connection diagram (Arduino Uno)

```mermaid
flowchart LR
  subgraph ENC[Rotary encoder]
    A[Outer terminal A]
    B[Outer terminal B]
    SW[Button terminal 1]
    COM[Middle and button terminal 2]
  end
  subgraph UNO[Arduino Uno]
    P2[Pin 2]
    P3[Pin 3]
    P4[Pin 4]
    P8[Pin 8]
    P9[Pin 9]
    P10[Pin 10]
    G[GND]
  end
  subgraph STEREO[Car stereo]
    KEY[KEY1]
    SG[GND]
  end
  A --- P2
  B --- P3
  SW --- P4
  COM --- G
  P8 ---|1.8 kΩ| KEY
  P9 ---|3.6 kΩ| KEY
  P10 ---|11.3 kΩ| KEY
  G --- SG
```

## Code (Arduino Uno)

```cpp
const int STEPS_PER_CLICK = 4;   // try 2 if one step needs two clicks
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
```

**Setup**

1. Upload the code.
2. Wire the circuit and power the board over USB.
3. Open the stereo's steering wheel learning menu.
4. Teach Volume Up (turn right), Volume Down (turn left) and Mute (push).

**ATtiny85 version (untested)**

| ATtiny85 pin | Connects to |
|---|---|
| 3 (PB4) | 3.6 kΩ to KEY1 |
| 4 | GND |
| 5 (PB0) | 1.8 kΩ to KEY1 |
| 6 (PB1) | Encoder outer terminal B |
| 7 (PB2) | Encoder outer terminal A |
| 8 | 5 V |

The push button connects from GND through 11.3 kΩ to KEY1. Add a 0.1 µF capacitor across pins 8 and 4.

To program it, use an Uno running **ArduinoISP** (10 µF between the Uno's RESET and GND; Uno 10, 11, 12, 13 to ATtiny pins 1, 5, 6, 7; plus 5 V and GND). Select Internal 8 MHz, burn the bootloader, then upload using the programmer.

```cpp
const int STEPS_PER_CLICK = 4;
volatile int steps = 0, count = 0;
volatile byte last = 3;

ISR(PCINT0_vect) {
  const int8_t table[16] = {0,-1,1,0, 1,0,0,-1, -1,0,0,1, 0,1,-1,0};
  byte now = (digitalRead(2) << 1) | digitalRead(1);
  count += table[(last << 2) | now];
  last = now;
  if (count >= STEPS_PER_CLICK)  { if (steps < 3) steps++;  count = 0; }
  if (count <= -STEPS_PER_CLICK) { if (steps > -3) steps--; count = 0; }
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
  pinMode(1, INPUT_PULLUP);
  last = (digitalRead(2) << 1) | digitalRead(1);
  PCMSK = _BV(PCINT1) | _BV(PCINT2);
  GIMSK |= _BV(PCIE);
}

void loop() {
  if (steps > 0)      { press(0); noInterrupts(); steps--; interrupts(); }
  else if (steps < 0) { press(4); noInterrupts(); steps++; interrupts(); }
}
```

**Troubleshooting**

|     Problem        |                  Fix                               |
|--------------------|----------------------------------------------------|
| Direction reversed | Swap the two encoder outer wires                   |
| Volume jumps       | Add 0.1 µF from each encoder outer terminal to GND |
| Stereo won't learn | Temporarily raise `delay(200)` to `delay(1000)`    |
| No response        | Check the shared ground, or try KEY2               |

**Contributing**

Issues and pull requests are welcome.
