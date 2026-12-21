
#include <Adafruit_TinyUSB.h>
#include <Adafruit_NeoPixel.h>

// Change these numbers if your PCB uses different pins
int touchPins[4] = {1, 2, 3, 4};
int potPins[2]   = {5, 6};
int swPins[3]    = {8, 9, 10};
int encA         = 11;
int encB         = 12;
int ledPin       = 14;
int ledCount     = 4;

int touchNotes[4] = {60, 62, 64, 65}; // C, D, E, F
int swNotes[3]    = {67, 69, 71};     // G, A, B
int potCC[2]      = {1, 7};           // mod wheel, volume
int encCC         = 74;               // filter

int touchLimit = 30000; // tweak after testing

Adafruit_USBD_MIDI midi;
Adafruit_NeoPixel leds(ledCount, ledPin, NEO_GRB + NEO_KHZ800);

bool touchWasDown[4];
bool swWasDown[3];
int lastPot[2] = {-1, -1};
int lastEncA;
int knobVal = 64;

void noteOn(int note) {
  uint8_t msg[3] = {0x90, (uint8_t)note, 100};
  midi.write(msg, 3);
}

void noteOff(int note) {
  uint8_t msg[3] = {0x80, (uint8_t)note, 0};
  midi.write(msg, 3);
}

void cc(int num, int val) {
  uint8_t msg[3] = {0xB0, (uint8_t)num, (uint8_t)val};
  midi.write(msg, 3);
}

void setup() {
  midi.setStringDescriptor("MIDI Keypad");
  midi.begin();

  for (int i = 0; i < 3; i++) pinMode(swPins[i], INPUT_PULLUP);
  pinMode(encA, INPUT_PULLUP);
  pinMode(encB, INPUT_PULLUP);
  lastEncA = digitalRead(encA);

  leds.begin();
  leds.setBrightness(40);
  leds.fill(leds.Color(20, 10, 40));
  leds.show();
}

void loop() {
  // Touch pads
  for (int i = 0; i < 4; i++) {
    bool down = touchRead(touchPins[i]) > touchLimit;
    if (down && !touchWasDown[i]) {
      noteOn(touchNotes[i]);
      leds.setPixelColor(i, leds.Color(0, 180, 255));
      leds.show();
    }
    if (!down && touchWasDown[i]) {
      noteOff(touchNotes[i]);
      leds.setPixelColor(i, leds.Color(20, 10, 40));
      leds.show();
    }
    touchWasDown[i] = down;
  }

  // Switches
  for (int i = 0; i < 3; i++) {
    bool down = digitalRead(swPins[i]) == LOW;
    if (down && !swWasDown[i]) noteOn(swNotes[i]);
    if (!down && swWasDown[i]) noteOff(swNotes[i]);
    swWasDown[i] = down;
  }

  // Encoder
  int a = digitalRead(encA);
  if (a != lastEncA && a == LOW) {
    if (digitalRead(encB) != a) knobVal += 2;
    else knobVal -= 2;
    knobVal = constrain(knobVal, 0, 127);
    cc(encCC, knobVal);
  }
  lastEncA = a;

  // Slide pots
  for (int i = 0; i < 2; i++) {
    int val = map(analogRead(potPins[i]), 0, 4095, 0, 127);
    if (abs(val - lastPot[i]) > 1) {
      lastPot[i] = val;
      cc(potCC[i], val);
    }
  }

  delay(5);
}
