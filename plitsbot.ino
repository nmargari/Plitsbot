/********** PlitsBot - fire-fighting unmanned ground vehicle (UGV)
* Purpose
*   The mC (Arduino UNO) controls a 4WD vehicle that stays idle until
*   one of three flame sensors detects fire. It then turns in place
*   toward the flame, drives forward until the sonar measures 50 cm
*   from the burning obstacle, stops, and activates a water pump. A
*   servo sweeps the water hose left-right until the center flame
*   sensor no longer detects fire; then the vehicle returns to idle.
* Hardware
*   - Motors: four DC gear motors driven by two L293D chips wired in
*     parallel. D7/D6 drive IN1/IN2 (left side), D5/D4 drive IN3/IN4
*     (right side). Enables EN1,2 (D10) and EN3,4 (D9) are held HIGH
*     (no speed control, on/off only).
*   - Pump: mini submersible water pump (3-5V DC, ~180 mA) driven by
*     IN1 of a third L293D on D2; pump (+) on OUT1, pump (-) on the
*     common GND. EN1,2 of this chip is tied permanently to 5V.
*   - Sonar: HC-SR04 with Trig on D12 and Echo on D11, fixed and
*     facing forward. Powered from the Arduino 5V rail.
*   - Servo: MG996R signal on D3; carries the water hose and sweeps it
*     during extinguishing.
*   - Flame sensors: three LM393 IR modules, DOUT on D13 (left),
*     D8 (center) and A5 (right, used as digital input). The output
*     is active-LOW (LOW = flame detected).
*   - Power: 2 × 18650 Li-ion battery pack feeds VCC2 of the L293D chips;
*     the Arduino 5V rail feeds logic (VCC1), sonar, servo and flame
*     sensors. All grounds are joined in a single common GND network.
*   - One 100 nF ceramic decoupling capacitor across VCC2 and GND of
*     each L293D and one bulk electrolytic capacitor across the
*     battery input rails.
* Software
*   Uses the Arduino Servo library (attach(), write()) and the
*   standard library calls pinMode(), digitalRead(), digitalWrite(),
*   pulseIn() and delay(). The control logic is a finite behavior
*   loop that follows the project flow chart.
* Reference
*   v1.1, N. Margaritis, Jul. 2026. File: plitsbot.ino
*   Developed and simulated in Autodesk Tinkercad.
**********/

#include <Servo.h>

/* pin assignment for the water pump (L293D #3, channel 1) */
const int PUMP_PIN        = 2;    // HIGH runs the pump, LOW stops it

/* pin assignment for the hose servo */
const int SERVO_PIN       = 3;    // servo signal pin

/* pin assignments for the motor driver ICs (L293D #1 and #2,
 * driven in parallel: chip #1 front wheels, chip #2 rear wheels) */
const int RIGHT_IN4       = 4;    // right side, (-) direction input
const int RIGHT_IN3       = 5;    // right side, (+) direction input
const int LEFT_IN2        = 6;    // left side, (-) direction input
const int LEFT_IN1        = 7;    // left side, (+) direction input
const int EN_RIGHT        = 9;    // EN3,4 of both chips, held HIGH
const int EN_LEFT         = 10;   // EN1,2 of both chips, held HIGH

/* pin assignments for the HC-SR04 sonar */
const int ECHO_PIN        = 11;   // echo pulse input
const int TRIG_PIN        = 12;   // trigger pulse output

/* pin assignments for the flame sensors (DOUT, active-LOW) */
const int FLAME_LEFT_PIN  = 13;   // left flame sensor
const int FLAME_MID_PIN   = 8;    // center flame sensor
const int FLAME_RIGHT_PIN = A5;   // right flame sensor (digital in)

/* behavioural constants */
const int FLAME_ACTIVE    = LOW;  // sensor level meaning "flame"
const int STOP_DIST_CM    = 50;   // extinguishing distance in cm
const int SERVO_CENTER    = 90;   // hose pointing straight ahead
const int SWEEP_LEFT      = 120;  // hose sweep left limit
const int SWEEP_RIGHT     = 60;   // hose sweep right limit
const int SWEEP_DELAY     = 300;  // ms between sweep end-points

Servo hoseServo;                  // servo that carries the hose

/******** function flameAt
* Purpose
*   Checks whether a given flame sensor currently detects fire.
* Arguments
*   sensorPin  Pin number of the sensor DOUT (int, by-value).
* Results
*   Returns true when the sensor detects a flame, false otherwise
*   (boolean). No side effects.
* Hardware
*   Reads one of FLAME_LEFT_PIN, FLAME_MID_PIN, FLAME_RIGHT_PIN.
* Software
*   Uses digitalRead(). The LM393 module output is active-LOW, so
*   the reading is compared against FLAME_ACTIVE.
* Reference
*   v1.1, N. Margaritis, Jul. 2026.
********/
boolean flameAt(int sensorPin) {
  return (digitalRead(sensorPin) == FLAME_ACTIVE);
}

/******** function readDistanceCm
* Purpose
*   Measures the free distance in front of the HC-SR04 sonar.
* Arguments
*   None.
* Results
*   Returns the measured distance in centimetres (long). A value of
*   0 from pulseIn() (time-out, no echo) is mapped to the maximum
*   range so that the vehicle treats it as free space.
* Hardware
*   Uses TRIG_PIN as output and ECHO_PIN as input.
* Software
*   Uses pulseIn() with a 25 ms time-out. The echo time in us is
*   divided by 58 to convert to cm (speed of sound ~343 m/s).
* Reference
*   v1.1, N. Margaritis, Jul. 2026.
********/
long readDistanceCm(void) 
{
  long echoTime;                  // echo pulse duration in us
  long distance;                  // computed distance in cm

  /* transmit a clean 10 us trigger pulse */
  digitalWrite(TRIG_PIN, LOW);
  delayMicroseconds(2);
  digitalWrite(TRIG_PIN, HIGH);
  delayMicroseconds(10);
  digitalWrite(TRIG_PIN, LOW);

  /* read the echo pulse and convert it to centimetres */
  echoTime = pulseIn(ECHO_PIN, HIGH, 25000);  // 25 ms time-out
  if (echoTime == 0) 
  {            // no echo received
    distance = 400;               // treat as maximum range
  } 
  else 
  {
    distance = echoTime / 58;     // us to cm conversion
  }
  
  return distance;
}

/******** function moveForward
* Purpose
*   Drives all four motors forward.
* Arguments
*   None.
* Results
*   Returns nothing. Side effect: sets the direction inputs of the
*   two motor L293Ds so that both sides run forward.
* Hardware
*   Uses LEFT_IN1/IN2 and RIGHT_IN3/IN4.
* Software
*   Uses digitalWrite(). The enables are already held HIGH.
* Reference
*   v1.1, N. Margaritis, Jul. 2026.
********/
void moveForward(void) 
{
  digitalWrite(LEFT_IN1, HIGH);   // left side forward
  digitalWrite(LEFT_IN2, LOW);
  digitalWrite(RIGHT_IN3, HIGH);  // right side forward
  digitalWrite(RIGHT_IN4, LOW);
}

/******** function stopMotors
* Purpose
*   Stops all four drive motors.
* Arguments
*   None.
* Results
*   Returns nothing. Side effect: clears all direction inputs, so
*   both L293D bridges brake to a stop.
* Hardware
*   Uses LEFT_IN1/IN2 and RIGHT_IN3/IN4.
* Software
*   Uses digitalWrite().
* Reference
*   v1.1, N. Margaritis, Jul. 2026.
********/
void stopMotors(void) 
{
  digitalWrite(LEFT_IN1, LOW);    // left side stop
  digitalWrite(LEFT_IN2, LOW);
  digitalWrite(RIGHT_IN3, LOW);   // right side stop
  digitalWrite(RIGHT_IN4, LOW);
}

/******** function turnLeft
* Purpose
*   Starts a left turn in place (tank turn).
* Arguments
*   None.
* Results
*   Returns nothing. Side effect: left side runs backward and right
*   side runs forward. The motors keep turning until another motion
*   function is called.
* Hardware
*   Uses LEFT_IN1/IN2 and RIGHT_IN3/IN4.
* Software
*   Uses digitalWrite().
* Reference
*   v1.1, N. Margaritis, Jul. 2026.
********/
void turnLeft(void) 
{
  digitalWrite(LEFT_IN1, LOW);    // left side backward
  digitalWrite(LEFT_IN2, HIGH);
  digitalWrite(RIGHT_IN3, HIGH);  // right side forward
  digitalWrite(RIGHT_IN4, LOW);
}

/******** function turnRight
* Purpose
*   Starts a right turn in place (tank turn).
* Arguments
*   None.
* Results
*   Returns nothing. Side effect: left side runs forward and right
*   side runs backward. The motors keep turning until another motion
*   function is called.
* Hardware
*   Uses LEFT_IN1/IN2 and RIGHT_IN3/IN4.
* Software
*   Uses digitalWrite().
* Reference
*   v1.1, N. Margaritis, Jul. 2026.
********/
void turnRight(void) 
{
  digitalWrite(LEFT_IN1, HIGH);   // left side forward
  digitalWrite(LEFT_IN2, LOW);
  digitalWrite(RIGHT_IN3, LOW);   // right side backward
  digitalWrite(RIGHT_IN4, HIGH);
}

/******** function setPump
* Purpose
*   Switches the water pump on or off.
* Arguments
*   state  Desired pump state (int, by-value). HIGH runs the pump,
*          LOW stops it.
* Results
*   Returns nothing. Side effect: drives IN1 of the pump L293D.
* Hardware
*   Uses PUMP_PIN (L293D #3, EN1,2 tied to 5V).
* Software
*   Uses digitalWrite().
* Reference
*   v1.1, N. Margaritis, Jul. 2026.
********/
void setPump(int state) 
{
  digitalWrite(PUMP_PIN, state);  // HIGH = pump on, LOW = pump off
}

/******** function extinguishFire
* Purpose
*   Extinguishes the fire in front of the vehicle: runs the pump and
*   sweeps the hose left-right until the center flame sensor no
*   longer detects fire.
* Arguments
*   None.
* Results
*   Returns nothing. Side effects: pump runs during the procedure
*   and stops at the end; the servo ends centered.
* Hardware
*   Uses PUMP_PIN, SERVO_PIN and FLAME_MID_PIN.
* Software
*   Uses the Servo library write() call and delay().
* Reference
*   v1.1, N. Margaritis, Jul. 2026.
********/
void extinguishFire(void) 
{
  setPump(HIGH);                  // start spraying water

  /* sweep the hose until the flame is out */
  while (flameAt(FLAME_MID_PIN)) 
  {
    hoseServo.write(SWEEP_LEFT);  // sweep to the left limit
    delay(SWEEP_DELAY);
    hoseServo.write(SWEEP_RIGHT); // sweep to the right limit
    delay(SWEEP_DELAY);
  }

  setPump(LOW);                   // flame is out: stop the pump
  hoseServo.write(SERVO_CENTER);  // hose back to center
}

/* standard Arduino initialization, runs once at power-up */
void setup() 
{
  /* configure the pump pin and make sure the pump is off */
  pinMode(PUMP_PIN, OUTPUT);
  setPump(LOW);

  /* configure the motor driver pins */
  pinMode(LEFT_IN1, OUTPUT);
  pinMode(LEFT_IN2, OUTPUT);
  pinMode(RIGHT_IN3, OUTPUT);
  pinMode(RIGHT_IN4, OUTPUT);
  pinMode(EN_LEFT, OUTPUT);
  pinMode(EN_RIGHT, OUTPUT);
  stopMotors();

  /* arm both motor drivers permanently (on/off control only) */
  digitalWrite(EN_LEFT, HIGH);
  digitalWrite(EN_RIGHT, HIGH);

  /* configure the sonar pins */
  pinMode(TRIG_PIN, OUTPUT);
  pinMode(ECHO_PIN, INPUT);

  /* configure the flame sensor pins */
  pinMode(FLAME_LEFT_PIN, INPUT);
  pinMode(FLAME_MID_PIN, INPUT);
  pinMode(FLAME_RIGHT_PIN, INPUT);

  /* attach the hose servo and point it straight ahead */
  hoseServo.attach(SERVO_PIN);
  hoseServo.write(SERVO_CENTER);
  delay(500);                     // allow the servo to settle
}

/* standard Arduino main loop, repeats forever */
void loop() 
{
  /* idle: stand still and watch the three flame sensors */
  if (!flameAt(FLAME_LEFT_PIN) && !flameAt(FLAME_MID_PIN) && !flameAt(FLAME_RIGHT_PIN)) 
  {
    stopMotors();
    return;                       // nothing burning - stay idle
  }

  /* align: turn in place until the center sensor sees the flame */
  if (!flameAt(FLAME_MID_PIN)) 
  {
    if (flameAt(FLAME_LEFT_PIN)) 
    {
      turnLeft();                 // flame is to the left
    } 
    else 
    {
      turnRight();                // flame is to the right
    }
    
    while (!flameAt(FLAME_MID_PIN)) 
    {
      ;                           // keep turning until centered
    }
    
    stopMotors();
  }

  /* approach: drive forward while the center sensor holds the
   * flame, until the sonar reads STOP_DIST_CM or closer */
  moveForward();
  while (flameAt(FLAME_MID_PIN)) 
  {
    if (readDistanceCm() <= STOP_DIST_CM) 
    {
      stopMotors();
      extinguishFire();           // pump + hose sweep until out
      
      return;                     // back to idle state
    }
  }

  /* flame lost during approach: stop and return to idle; if a
   * side sensor still sees it, the next loop pass re-aligns */
  stopMotors();
}
