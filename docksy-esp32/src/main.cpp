#include <Arduino.h>  


constexpr int HALL_PIN = 33;
constexpr int BUZZER_PIN = 13;
constexpr int NUM_READINGS= 20;
constexpr int NEAR_CHANGE=250;
constexpr int AWAY_CHANGE=150;


int baseline=0;
bool phoneHere=false;
bool warning = false;          
unsigned long liftTime = 0;    
unsigned long lastPrint = 0;  

int readHallSensor();


void setup() 
{
  Serial.begin(115200);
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
  int sensorValue = readHallSensor();
  int change = abs(sensorValue - baseline);
  if (phoneHere==false && change>=NEAR_CHANGE)
  {
    phoneHere=true;
    warning = false;  
    Serial.println("PHONE DETECTED!");
    tone(BUZZER_PIN, 1000, 200);
  }
  else if (phoneHere==true && change<=AWAY_CHANGE)
  {
    phoneHere=false;
    Serial.println("PHONE REMOVED!");
    liftTime = millis();  
    
  }


  if (!phoneHere && !warning && liftTime > 0 && millis() - liftTime >= 2000)
  {
    warning = true;                              
    Serial.println("WARNING!");
    tone(BUZZER_PIN, 2000);                     
  }

 
  if (millis() - lastPrint >= 500)
  {
    lastPrint = millis();
    Serial.printf("Sensor: %d mV, change: %d mV\n", sensorValue, change);  // CHANGED: one line replaces the six prints
  }

    if (phoneHere==false && change>=NEAR_CHANGE)
  {
    phoneHere=true;
    warning = false;
    noTone(BUZZER_PIN);   // add this: stops the warning beep
    Serial.println("PHONE DETECTED!");
    tone(BUZZER_PIN, 1000, 200);
  }
  
 
}



  


// put function definitions here:
