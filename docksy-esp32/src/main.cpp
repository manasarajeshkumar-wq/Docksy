#include <Arduino.h>  
#include <Wire.h>
#include <U8g2lib.h>
#include "alarm_audit.h"


U8G2_SSD1306_128X64_NONAME_F_HW_I2C oled(U8G2_R0,U8X8_PIN_NONE,22,21);

constexpr int HALL_PIN = 33;
constexpr int BUZZER_PIN = 13;
constexpr int NUM_READINGS= 20;
constexpr int NEAR_CHANGE=250;
constexpr int AWAY_CHANGE=150;
constexpr unsigned long DEBOUNCE_MS = 30;

enum State {WAITING, FOCUS, GRACE, WARNING};
State currentState = WAITING;


int baseline=0;
bool phoneHere=false;       
unsigned long liftTime = 0;    
unsigned long lastPrint = 0; 
bool rawNear=false;
unsigned long lastChange = 0;


int readHallSensor();
void happyFace();
void worriedFace();
void angryFace();

const char* actions[] = {
  "Lift 4 seconds",
  "Bump desk",
  "Lift 1 second",
  "Lift 4 seconds",
  "Nudge phone",
  "Lift slowly, hold 3 seconds",
  "Metal or magnet nearby",
  "Lift with other hand, 4 seconds",
  "Tug cable (next round: wave hand)",
  "Lift 4 seconds"
};
int trialNum = 0;

void setup() 
{
  Serial.begin(115200);
  startAlarmAudit();
  oled.begin();
  happyFace();
  pinMode(HALL_PIN, INPUT);
  Serial.println("DOCKSY IS AWAKE!");
  delay(2000);
  long total = 0;
  for (int i=1; i<=50;i++)
  {
    total+=readHallSensor();
    delay(10);
  }
  baseline = total / 50;
  Serial.print("Baseline: ");
  Serial.print(baseline);
  Serial.println(" mV");
}

constexpr int SCREEN_W = 128;
constexpr int SCREEN_H = 64;
constexpr int EYE_W = 36;
constexpr int EYE_H = 36;
constexpr int EYE_RADIUS = 8;
constexpr int EYE_GAP = 14;
constexpr int LOOK_X = 12;
constexpr int LOOK_Y = 4;
constexpr float BOB = 1.0f;
constexpr unsigned long BLINK_MS = 3200;
constexpr unsigned long FRAME_MS = 33;

enum Mood { HAPPY, WORRIED, ANGRY };

const float MOODS[3][6] = {
    {100, 100, 0, 0, 45, 0},
    {100, 100, 0, 0, 20, 40},
    {100, 95, 50, 0, 0, 0},
};

Mood mood = HAPPY;
float cur[6] = {100, 100, 0, 0, 45, 0};
float lookX = 0, lookY = 0;
float targetX = 0, targetY = 0;
bool blinking = false;
unsigned long blinkStart = 0, nextBlink = 1000, nextLook = 800, lastFrame = 0;

void happyFace() { mood = HAPPY; }
void worriedFace() { mood = WORRIED; }
void angryFace() { mood = ANGRY; }

int roundInt(float v) { return (int)floorf(v + 0.5f); }

void roundBox(int x, int y, int w, int h, int r)
{
    int maxR = (min(w, h) - 2) / 2;
    if (r > maxR) r = maxR;
    if (r < 1) oled.drawBox(x, y, w, h);
    else oled.drawRBox(x, y, w, h, r);
}

void drawEyes(float open, float bob)
{
    for (int e = 0; e < 2; e++)
    {
        int w = roundInt(EYE_W * cur[0] / 100);
        int h = max(1, roundInt(EYE_H * cur[1] / 100 * open));
        float side = (EYE_GAP + EYE_W) / 2.0f;
        float cx = SCREEN_W / 2 + (e == 0 ? -side : side) + lookX;
        float cy = SCREEN_H / 2 + lookY + bob;
        int x = roundInt(cx - w / 2.0f);
        int y = roundInt(cy - h / 2.0f);

        oled.setDrawColor(1);
        roundBox(x, y, w, h, EYE_RADIUS);

        oled.setDrawColor(0);
        int left = x - 1, right = x + w, top = y - 1;
        int innerX = (e == 0) ? right : left;
        int outerX = (e == 0) ? left : right;

        int inner = roundInt(h * cur[2] / 100);
        if (inner > 0) oled.drawTriangle(outerX, top, innerX, top, innerX, top + inner);

        int outer = roundInt(h * cur[3] / 100);
        if (outer > 0) oled.drawTriangle(innerX, top, outerX, top, outerX, top + outer);

        int flat = roundInt(h * cur[5] / 100);
        if (flat > 0) oled.drawBox(left, top, w + 2, flat + 1);

        int bottom = roundInt(h * cur[4] / 100);
        if (bottom > 0) roundBox(x - 2, y + h - bottom, w + 4, h + bottom, (w + 4) / 2);
    }
    oled.setDrawColor(1);
}

void updateEyes()
{
    unsigned long now = millis();
    if (now - lastFrame < FRAME_MS) return;
    lastFrame = now;

    for (int i = 0; i < 6; i++) cur[i] += (MOODS[mood][i] - cur[i]) * 0.22f;

    if ((long)(now - nextLook) >= 0)
    {
        bool centre = random(0, 10) < 3;
        targetX = centre ? 0 : random(-LOOK_X, LOOK_X + 1);
        targetY = centre ? 0 : random(-LOOK_Y, LOOK_Y + 1);
        nextLook = now + random(1200, 3500);
    }
    lookX += (targetX - lookX) * 0.22f;
    lookY += (targetY - lookY) * 0.22f;

    float open = 1;
    if (!blinking && (long)(now - nextBlink) >= 0) { blinking = true; blinkStart = now; }
    if (blinking)
    {
        float progress = (now - blinkStart) / 150.0f;
        if (progress >= 1)
        {
            blinking = false;
            nextBlink = now + random(BLINK_MS * 6 / 10, BLINK_MS * 14 / 10);
        }
        else open = 1 - 0.9f * sinf(PI * progress);
    }

    oled.clearBuffer();
    drawEyes(open, BOB * sinf(now * 0.0025f));
    oled.sendBuffer();
}


int readHallSensor() {
  int total = 0;
  for (int i = 1; i <= NUM_READINGS; i++) {
    total += analogReadMilliVolts(HALL_PIN);
    delay(5); // Small delay to allow for sensor stabilization
  }
  return total / NUM_READINGS; // Return the average reading
}


void loop() 
{
  if (Serial.read() == 'n' && trialNum < 100)
{
  Serial.print("TRIAL ");
  Serial.print(trialNum + 1);
  Serial.print(": ");
  Serial.println(actions[trialNum % 10]);
  trialNum++;
}
  int sensorValue = readHallSensor();
  int change = abs(sensorValue - baseline);

  bool currentNear=rawNear;
  if (rawNear==false && change>=NEAR_CHANGE)
  {
    currentNear=true;  // Phone is near now
  }

  else if (rawNear==true && change<=AWAY_CHANGE)
  {
    currentNear=false;  // Phone is away now
  }

  if (currentNear!= rawNear)
  {
    rawNear=currentNear;
    lastChange=millis();  
  }




  if (rawNear!=phoneHere && millis()-lastChange>=DEBOUNCE_MS)  

  {
    phoneHere=rawNear;
    
    if (phoneHere==true)  // Phone is placed on the dock
    {
      if (currentState == GRACE || currentState == WARNING)  // The phone is back from a pickup
      {
        auditPickup(liftTime, millis() - liftTime, currentState == WARNING);
      }
      currentState = FOCUS;
      happyFace();
      liftTime = 0;
      noTone(BUZZER_PIN);
      Serial.println("PHONE DETECTED!");
      tone(BUZZER_PIN, 1000, 200);
  }

    else
    {
      currentState = GRACE;
      worriedFace();
      Serial.println("PHONE REMOVED!");
      liftTime = millis();  // Start the timer for the warning
      
    }

  }

  if (currentState == GRACE && millis() - liftTime >= 2000) // If the phone has been removed for more than 2 seconds
  {
    currentState = WARNING; 
    angryFace();                           
    Serial.println("WARNING!");
    tone(BUZZER_PIN, 2000);                     
  }


  if (millis() - lastPrint >= 2000)  
  {
    lastPrint = millis();
    Serial.printf("Sensor: %d mV, change: %d mV\n", sensorValue, change);  // Print sensor value and change every 500 ms
  }

  if (rawNear == phoneHere)
  {
    updateEyes();
  }
}




  



