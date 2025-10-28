#include <SoftwareSerial.h>
#include <DFRobotDFPlayerMini.h>

const int TRIG_PIN    = 6;
const int ECHO_PIN    = 7;
const int BUZZER_PIN  = 12;

SoftwareSerial mp3Serial(11, 10);  
DFRobotDFPlayerMini mp3;

const float T1 = 40.0;  
const float T2 = 60.0;  
const float T3 = 80.0;   
const float T4 = 100.0;  
const float BAD = 9999.0;

const int STABLE_N = 3;

int lastZone = -1;        
int pendingZone = -1;       
int pendingCount = 0;      

float readDistanceCm() {
  digitalWrite(TRIG_PIN, LOW);  delayMicroseconds(2);
  digitalWrite(TRIG_PIN, HIGH); delayMicroseconds(10);
  digitalWrite(TRIG_PIN, LOW);
  unsigned long du = pulseIn(ECHO_PIN, HIGH, 25000);  
  if (du == 0) return BAD;
  return du * 0.034f / 2.0f;
}

int distanceToZone(float d) {
  if (d == BAD || d >= T4) return 0;
  if (d < T1)  return 1;
  if (d < T2)  return 2;
  if (d < T3)  return 3;
  return 4; 
}

void enterZone(int zone) {
  if (zone == 0) {
    noTone(BUZZER_PIN);
    mp3.stop();
  } else if (zone == 1) {
    mp3.stop();
    tone(BUZZER_PIN, 1200);         
  } else {
    noTone(BUZZER_PIN);
    mp3.play(zone - 1);
  }
}

void setup() {
  pinMode(TRIG_PIN, OUTPUT);
  pinMode(ECHO_PIN, INPUT);
  pinMode(BUZZER_PIN, OUTPUT);

  Serial.begin(9600);
  delay(500);

  mp3Serial.begin(9600);
  Serial.println("Power up, waiting SD...");
  delay(1500);  

  bool ok = false;
  for (int i = 0; i < 5; i++) {
    Serial.print("Try begin #"); Serial.println(i + 1);
    if (mp3.begin(mp3Serial)) { ok = true; break; }
    delay(400);
  }
  if (ok) {
    Serial.println("DFPlayer ok!");
    mp3.volume(24); 
  } else {
    Serial.println("DFPlayer init failed. Check wiring/SD.");
  }

  lastZone = 0; 
}

void loop() {
  float d = readDistanceCm();
  int z = distanceToZone(d);

  if (z != pendingZone) {
    pendingZone = z;
    pendingCount = 1;
  } else if (pendingCount < STABLE_N) {
    pendingCount++;
  }

  if (pendingCount == STABLE_N && pendingZone != lastZone) {
    enterZone(pendingZone);
    lastZone = pendingZone;
  }

  if (lastZone == 1) {
    tone(BUZZER_PIN, 1200); delay(140);
    noTone(BUZZER_PIN);     delay(90);
  } else {
    delay(120);
  }

  Serial.print("Distance: "); Serial.print(d);
  Serial.print(" cm  Zone: "); Serial.println(z);
}