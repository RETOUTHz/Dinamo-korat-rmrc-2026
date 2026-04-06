#include <Arduino_RouterBridge.h>
#include <zephyr/kernel.h>
#include "motor.h"
#include "joy.h"
#include <Servo.h>

JOY joy;

struct k_timer my_timer;

void robotctl();

Servo servo;
int servo_pos = 90;

uint64_t ptime = 0;
uint32_t joy_timeout = 0;

int16_t m1_cmd = 0;
int16_t m2_cmd = 0;

int8_t throttle = 0;
int8_t steer = 0;

int robot_mode = 2;

#define DEADZONE 10
#define MAX_RPM 300

void TimerHandler(struct k_timer *timer_id) {
  call_speed_a();
  speed_control_a();

  call_speed_b();
  speed_control_b();

  read_ESPNow();
}

void setup() {

  servo.attach(7);
  servo.write(0);

  delay(1000);

  Bridge.begin();

  gain_init();

  pinMode(MOTOR_ENC_A_A, INPUT);
  pinMode(MOTOR_ENC_A_B, INPUT);

  pinMode(MOTOR_ENC_B_A, INPUT);
  pinMode(MOTOR_ENC_B_B, INPUT);

  attachInterrupt(digitalPinToInterrupt(MOTOR_ENC_A_A), motor_a_callback, RISING);
  attachInterrupt(digitalPinToInterrupt(MOTOR_ENC_B_A), motor_b_callback, RISING);

  k_timer_init(&my_timer, TimerHandler, NULL);
  k_timer_start(&my_timer, K_MSEC(10), K_MSEC(10));

  analogWriteResolution(10);

  delay(100);

  analogWrite(MOTOR_A_PWM1, 0);
  analogWrite(MOTOR_A_PWM2, 0);
  analogWrite(MOTOR_B_PWM1, 0);
  analogWrite(MOTOR_B_PWM2, 0);

  Serial.begin(9600);
  Monitor.begin(9600);

  delay(100);
}

void loop() {

  robotctl();

  if (millis() - ptime >= 10) {

    Monitor.print("joy_Ly:");
    Monitor.print(joy.Ly);
    Monitor.print("\t");

    Monitor.print("cmd_left:");
    Monitor.print(motor_b.setpoint);
    Monitor.print("\t");

    Monitor.print("rpm_left:");
    Monitor.print(motor_b.filter_rpm);
    Monitor.print("\t");

    Monitor.print("pwm_left:");
    Monitor.print(motor_b.output);
    Monitor.print("\t");

    Monitor.print("joy_Ry:");
    Monitor.print(joy.Ry);
    Monitor.print("\t");

    Monitor.print("cmd_right:");
    Monitor.print(motor_a.setpoint);
    Monitor.print("\t");

    Monitor.print("rpm_right:");
    Monitor.print(motor_a.filter_rpm);
    Monitor.print("\t");

    Monitor.print("pwm_right:");
    Monitor.print(motor_a.output);
    Monitor.print("\t");

    Monitor.print("mode:");
    Monitor.print(robot_mode);

    Monitor.print("\n");

    ptime = millis();
  }
}

void apply_deadzone() {

  if (abs(joy.Ly) < DEADZONE) joy.Ly = 0;
  if (abs(joy.Ry) < DEADZONE) joy.Ry = 0;
  if (abs(joy.Lx) < DEADZONE) joy.Lx = 0;
  if (abs(joy.Rx) < DEADZONE) joy.Rx = 0;
}

void tank_drive() {

  apply_deadzone();

  m1_cmd = map(joy.Ry, -127, 127, -MAX_RPM, MAX_RPM);
  m2_cmd = map(joy.Ly, -127, 127, -MAX_RPM, MAX_RPM);

  motor_a.setpoint = m1_cmd;
  motor_b.setpoint = m2_cmd;
}

void left_arcade() {

  apply_deadzone();

  throttle = map(joy.Ly, -127, 127, MAX_RPM, -MAX_RPM);
  steer = map(joy.Rx, -127, 127, -40, 40);

  m1_cmd = throttle + steer;
  m2_cmd = throttle - steer;

  m1_cmd = constrain(m1_cmd, -MAX_RPM, MAX_RPM);
  m2_cmd = constrain(m2_cmd, -MAX_RPM, MAX_RPM);

  motor_a.setpoint = m1_cmd;
  motor_b.setpoint = m2_cmd;
}

void right_arcade() {

  apply_deadzone();

  throttle = map(joy.Ly, -127, 127, -MAX_RPM, MAX_RPM);
  steer = map(joy.Rx, -127, 127, -40, 40);

  m1_cmd = throttle + steer;
  m2_cmd = throttle - steer;

  m1_cmd = constrain(m1_cmd, -MAX_RPM, MAX_RPM);
  m2_cmd = constrain(m2_cmd, -MAX_RPM, MAX_RPM);

  motor_a.setpoint = m1_cmd;
  motor_b.setpoint = m2_cmd;
}

void robotctl() {

  // if (!joy.R1) {
  //   robot_mode = 0;
  // }
  if (!joy.L2) {
    robot_mode = 1;
  }
  else if (!joy.R2) {
    robot_mode = 2;
  }

  if (robot_mode == 1) {

    right_arcade();

  }
  else if (robot_mode == 2) {

    left_arcade();
    robotservo();

  }
  else {

    motor_a.setpoint = 0;
    motor_b.setpoint = 0;
  }
}


void robotservo() {
    if (servo_pos > 180) servo_pos = 179;
    if (servo_pos < 0) servo_pos = 1;

  if (!joy.R1) {
    servo_pos -= 10;
    if (servo_pos > 180) servo_pos = 180;
    servo.write(servo_pos);
    Serial.println(servo_pos);

    delay(10);
  }

  if (!joy.L1) {
    servo_pos += 10;
    servo.write(servo_pos);
    Serial.println(servo_pos);

    delay(10);
  }
}