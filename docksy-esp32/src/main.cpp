#include <Arduino.h>  


constexpr int HALL_PIN = 33;
constexpr int BUZZER_PIN = 13;

constexpr int NUM_READINGS= 20;


void setup() 
{
  Serial.begin(115200);
  pinMode(HALL_PIN, INPUT);
  Serial.println("DOCKSY IS AWAKE!");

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
  Serial.print(" Average Sensor Value: ");
  Serial.println(sensorValue);  
  Serial.print(" mV ");

  delay(500); // Delay for 500 milliseconds before the next reading
  // put your main code here, to run repeatedly:
}

// put function definitions here:
