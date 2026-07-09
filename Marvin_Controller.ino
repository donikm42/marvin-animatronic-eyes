//  X-axis joystick pin: A1
//  Y-axis joystick pin: A0
//  Trim potentiometer pin: A2
//  Button pin: 2

#include <Wire.h>
#include <Adafruit_PWMServoDriver.h>

Adafruit_PWMServoDriver pwm = Adafruit_PWMServoDriver();

#define SERVOMIN  140
#define SERVOMAX  520

// Servo assignments
#define SERVO_EYE_X 0
#define SERVO_EYE_Y 1
#define SERVO_UPPER_LEFT 2
#define SERVO_LOWER_LEFT 3
#define SERVO_UPPER_RIGHT 4
#define SERVO_LOWER_RIGHT 5

// Eyelid position ranges
#define UPPER_LID_OPEN 280
#define UPPER_LID_CLOSED 400
#define LOWER_LID_OPEN 280
#define LOWER_LID_CLOSED 400

// Mapping ranges
const int X_MIN = -25;
const int X_MAX = 25;
const int Y_MIN = -25;
const int Y_MAX = 25;

// Variables
int xval, yval;
int eyeXPulse, eyeYPulse;
int upperLeftPulse, lowerLeftPulse;
int upperRightPulse, lowerRightPulse;
int trimval;
int switchval = 0;

// Smoothing and timing
unsigned long lastBlinkTime = 0;
bool isBlinking = false;
int blinkDuration = 150; // milliseconds

unsigned long lastPrintTime = 0;

void setup() {
  Serial.begin(230400);
  Serial.println("Animatronic Eyes Starting...");
  
  pinMode(A0, INPUT);
  pinMode(A1, INPUT);
  pinMode(A2, INPUT);
  pinMode(2, INPUT);
  
  pwm.begin();
  pwm.setPWMFreq(60);
  
  delay(10);
}


void loop() {
  // Read joystick values
  xval = analogRead(A1);
  yval = analogRead(A0);

  if (millis() - lastPrintTime >= 50) {
  lastPrintTime = millis();
  
  int mappedX = map(xval, 0, 1023, X_MIN, X_MAX);
  int mappedY = map(yval, 0, 1023, Y_MIN, Y_MAX);
  
  Serial.print(- mappedY);
  Serial.print(",");
  Serial.print(- mappedX);
  Serial.print(",");
  Serial.println(!switchval);
  }

  // Read trim potentiometer (controls base eyelid openness)
  trimval = analogRead(A2);
  trimval = map(trimval, 0, 1023, -60, 60); // Adjust base openness
  
  // Read blink button
  switchval = digitalRead(2);
  
  // Map eye positions
  eyeXPulse = map(xval, 0, 1023, 220, 440);
  eyeYPulse = map(yval, 0, 1023, 250, 500);
  
  // Calculate eyelid following based on Y-axis (vertical eye movement)
  // When eyes look up (yval high), upper lids open more, lower lids close slightly
  // When eyes look down (yval low), upper lids close slightly, lower lids open more
  
  // Base eyelid positions (neutral when eyes centered)
  int baseUpper = 340; // Mid position between open and closed
  int baseLower = 340;
  
  // Calculate following offset based on Y position
  // Map yval to influence eyelid position (-60 to +60 range)
  int yFollowOffset = map(yval, 0, 1023, -60, 60);
  
  // Upper eyelids: open when eyes look up, close when eyes look down
  upperLeftPulse = baseUpper - yFollowOffset + trimval;
  upperLeftPulse = constrain(upperLeftPulse, UPPER_LID_OPEN, UPPER_LID_CLOSED);
  
  // Lower eyelids: close when eyes look up, open when eyes look down
  lowerLeftPulse = baseLower - yFollowOffset - trimval;
  lowerLeftPulse = constrain(lowerLeftPulse, LOWER_LID_OPEN, LOWER_LID_CLOSED);
  
  // Mirror for right eye (assuming mechanical mirroring)
  upperRightPulse = 680 - upperLeftPulse;
  lowerRightPulse = 680 - lowerLeftPulse;
  
  // Set eye positions
  pwm.setPWM(SERVO_EYE_X, 0, eyeXPulse);
  pwm.setPWM(SERVO_EYE_Y, 0, eyeYPulse);
  
  // Handle blinking
  if (switchval == LOW && !isBlinking) {
    // Start blink
    isBlinking = true;
    lastBlinkTime = millis();
    
    // Close all eyelids (blink position)
    pwm.setPWM(SERVO_UPPER_LEFT, 0, 440);   // Upper left closed
    pwm.setPWM(SERVO_LOWER_LEFT, 0, 280);   // Lower left closed
    pwm.setPWM(SERVO_UPPER_RIGHT, 0, 280);  // Upper right closed (mirrored)
    pwm.setPWM(SERVO_LOWER_RIGHT, 0, 440);  // Lower right closed (mirrored)
  } 
  else if (isBlinking && (millis() - lastBlinkTime >= blinkDuration)) {
    // End blink, return to normal following positions
    isBlinking = false;
  }
  
  // If not blinking, use normal eyelid following positions
  if (!isBlinking && switchval == HIGH) {
    pwm.setPWM(SERVO_UPPER_LEFT, 0, upperLeftPulse);
    pwm.setPWM(SERVO_LOWER_LEFT, 0, lowerLeftPulse);
    pwm.setPWM(SERVO_UPPER_RIGHT, 0, upperRightPulse);
    pwm.setPWM(SERVO_LOWER_RIGHT, 0, lowerRightPulse);
  }
  
  delay(5);
}