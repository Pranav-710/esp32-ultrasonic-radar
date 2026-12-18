#include <ESP32Servo.h>
#include <Adafruit_SH110X.h>

const int SERVO = 13;     // the servo's orange wire
const int TRIG = 15;
const int ECHO = 4;
const int RANGE = 50;       // cm at the edge of the screen
Servo turn;
Adafruit_SH1106G display(128, 64, &Wire);
int seen[181];            // the last reading at each angle (0: none)

int distanceCm() {
  digitalWrite(TRIG, HIGH);
  delayMicroseconds(10);
  digitalWrite(TRIG, LOW);
  long us = pulseIn(ECHO, HIGH, 25000);   // 0 if no echo
  return us / 58;
}

void look(int a) {
  turn.write(a);
  delay(12);
  seen[a] = distanceCm();

  display.clearDisplay();
  display.drawCircle(64, 0, 63, SH110X_WHITE);   // the radar at the top,
  display.drawCircle(64, 0, 31, SH110X_WHITE);   // looking down the screen
  float r = a * PI / 180;
  display.drawLine(64, 0, 64 + 63 * cos(r), 63 * sin(r), SH110X_WHITE);
  for (int i = 20; i <= 160; i++) {
    if (seen[i] > 0 && seen[i] < RANGE) {
      float k = seen[i] * 63.0 / RANGE, b = i * PI / 180;
      display.fillCircle(64 + k * cos(b), k * sin(b), 1, SH110X_WHITE);
    }
  }
  display.display();
}

// after each sweep, the nearest thing it saw
void nearest() {
  int best = -1;
  for (int i = 20; i <= 160; i++) {
    if (seen[i] > 0 && seen[i] < RANGE && (best < 0 || seen[i] < seen[best])) best = i;
  }
  if (best < 0) Serial.println("Nothing in range");
  else Serial.printf("Nearest: %d cm at %d°\n", seen[best], best);
}

void setup() {
  Serial.begin(115200);
  pinMode(TRIG, OUTPUT);
  pinMode(ECHO, INPUT);
  turn.attach(SERVO);
  Wire.begin();                           // SDA 21, SCL 22
  display.begin(0x3C, true);
}

void loop() {
  for (int a = 20; a <= 160; a++) look(a);
  nearest();
  for (int a = 160; a >= 20; a--) look(a);
  nearest();
}
