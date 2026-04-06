#define MOTOR_A_PWM1 3
#define MOTOR_A_PWM2 5

#define MOTOR_B_PWM1 6
#define MOTOR_B_PWM2 9

#define MOTOR_ENC_A_A 10
#define MOTOR_ENC_A_B 11

#define MOTOR_ENC_B_A 12
#define MOTOR_ENC_B_B 13

#define GEAR_MOTOR 200
#define ENCODER_PPR 11

#define MAXIMUM_DUTY_CYCLE 1023
#define MAXIMUM_RPM_SPEED 100

struct {
  int64_t pulse = 0;
  int64_t prev_pulse = 0;
  int8_t dir = 0;
  uint32_t deltatime_speed = 0;
  uint32_t pretime_speed = 0;
  float rpm = 0.00f;
  float filter_rpm = 0.00f;
  float alpha = 0.00f;

  float setpoint = 0.00f;
  float error = 0.00f;
  float sumerror = 0.00f;
  float max_sumerror = 0.00f;
  float preverror = 0.00f;
  float output = 0.00f;
  float kp = 0.00f;
  float ki = 0.00f;
  float kd = 0.00f;
} motor_a, motor_b;

void gain_init() {
  motor_a.alpha = 0.2;
  motor_a.kp = 15.0;
  motor_a.ki = 5.0;
  motor_a.kd = 1.0;
  motor_a.max_sumerror = 500;

  motor_b.alpha = 0.2;
  motor_b.kp = 15.0;
  motor_b.ki = 5.0;
  motor_b.kd = 1.0;
  motor_b.max_sumerror = 500;
}

void motor_a_callback() {
  if (digitalRead(MOTOR_ENC_A_B)) {
    motor_a.pulse--;
    motor_a.dir = -1;
  } else {
    motor_a.pulse++;
    motor_a.dir = 1;
  }

  motor_a.deltatime_speed = micros() - motor_a.pretime_speed;
  motor_a.pretime_speed = micros();
}

void call_speed_a() {
  if (motor_a.pulse != motor_a.prev_pulse) {

    if (motor_a.deltatime_speed > 800) {
      float f = (1 * 1e6f) / (float)motor_a.deltatime_speed;
      motor_a.rpm = (f / (ENCODER_PPR * GEAR_MOTOR)) * 60.0f * motor_a.dir;
    }

    motor_a.prev_pulse = motor_a.pulse;
  }

  if (micros() - motor_a.pretime_speed > 10000) {
    motor_a.rpm = 0.0f;
  }

  motor_a.filter_rpm = (motor_a.alpha * motor_a.rpm) + ((1.0f - motor_a.alpha) * motor_a.filter_rpm);
}

void motor_b_callback() {
  if (!digitalRead(MOTOR_ENC_B_B)) {
    motor_b.pulse--;
    motor_b.dir = -1;
  } else {
    motor_b.pulse++;
    motor_b.dir = 1;
  }

  motor_b.deltatime_speed = micros() - motor_b.pretime_speed;
  motor_b.pretime_speed = micros();
}

void call_speed_b() {
  if (motor_b.pulse != motor_b.prev_pulse) {

    if (motor_b.deltatime_speed > 800) {
      float f = (1 * 1e6f) / (float)motor_b.deltatime_speed;
      motor_b.rpm = (f / (ENCODER_PPR * GEAR_MOTOR)) * 60.0f * motor_b.dir;
    }

    motor_b.prev_pulse = motor_b.pulse;
  }

  if (micros() - motor_b.pretime_speed > 10000) {
    motor_b.rpm = 0.0f;
  }

  motor_b.filter_rpm = (motor_b.alpha * motor_b.rpm) + ((1.0f - motor_b.alpha) * motor_b.filter_rpm);
}

void motor_drive_a(int16_t duty) {
  if (duty > 0) {
    analogWrite(MOTOR_A_PWM1, 0);
    analogWrite(MOTOR_A_PWM2, abs(duty));
  } else if (duty < 0) {
    analogWrite(MOTOR_A_PWM1, abs(duty));
    analogWrite(MOTOR_A_PWM2, 0);
  } else {
    analogWrite(MOTOR_A_PWM1, 0);
    analogWrite(MOTOR_A_PWM2, 0);
  }
}

void motor_drive_b(int16_t duty) {
  if (duty > 0) {
    analogWrite(MOTOR_B_PWM1, 0);
    analogWrite(MOTOR_B_PWM2, abs(duty));
  } else if (duty < 0) {
    analogWrite(MOTOR_B_PWM1, abs(duty));
    analogWrite(MOTOR_B_PWM2, 0);
  } else {
    analogWrite(MOTOR_B_PWM1, 0);
    analogWrite(MOTOR_B_PWM2, 0);
  }
}

void speed_control_a() {
  motor_a.setpoint = (motor_a.setpoint > MAXIMUM_RPM_SPEED) ? MAXIMUM_RPM_SPEED : (motor_a.setpoint < -MAXIMUM_RPM_SPEED) ? -MAXIMUM_RPM_SPEED
                                                                                                                          : motor_a.setpoint;

  motor_a.error = motor_a.setpoint - motor_a.filter_rpm;
  motor_a.sumerror += motor_a.error;
  motor_a.sumerror = (motor_a.setpoint == 0) ? 0 : (motor_a.sumerror > motor_a.max_sumerror)  ? motor_a.max_sumerror
                                                 : (motor_a.sumerror < -motor_a.max_sumerror) ? -motor_a.max_sumerror
                                                                                              : motor_a.sumerror;


  float P = motor_a.error * motor_a.kp;
  float I = motor_a.sumerror * motor_a.ki;
  float D = (motor_a.error - motor_a.preverror) * motor_a.kd;

  motor_a.preverror = motor_a.error;

  motor_a.output = P + I + D;

  motor_a.output = (motor_a.output > MAXIMUM_DUTY_CYCLE) ? MAXIMUM_DUTY_CYCLE : (motor_a.output < -MAXIMUM_DUTY_CYCLE) ? -MAXIMUM_DUTY_CYCLE
                                                                                                                       : motor_a.output;
  motor_drive_a((motor_a.setpoint == 0) ? 0 : motor_a.output);
}

void speed_control_b() {
  motor_b.setpoint = (motor_b.setpoint > MAXIMUM_RPM_SPEED) ? MAXIMUM_RPM_SPEED : (motor_b.setpoint < -MAXIMUM_RPM_SPEED) ? -MAXIMUM_RPM_SPEED
                                                                                                                          : motor_b.setpoint;

  motor_b.error = motor_b.setpoint - motor_b.filter_rpm;
  motor_b.sumerror += motor_b.error;
  motor_b.sumerror = (motor_b.setpoint == 0) ? 0 : (motor_b.sumerror > motor_b.max_sumerror)  ? motor_b.max_sumerror
                                                 : (motor_b.sumerror < -motor_b.max_sumerror) ? -motor_b.max_sumerror
                                                                                              : motor_b.sumerror;

  float P = motor_b.error * motor_b.kp;
  float I = motor_b.sumerror * motor_b.ki;
  float D = (motor_b.error - motor_b.preverror) * motor_b.kd;

  motor_b.preverror = motor_b.error;

  motor_b.output = P + I + D;

  motor_b.output = (motor_b.output > MAXIMUM_DUTY_CYCLE) ? MAXIMUM_DUTY_CYCLE : (motor_b.output < -MAXIMUM_DUTY_CYCLE) ? -MAXIMUM_DUTY_CYCLE
                                                                                                                       : motor_b.output;
  motor_drive_b((motor_b.setpoint == 0) ? 0 : motor_b.output);
}

void motor_debug() {
  Monitor.print("setpoint_a: ");
  Monitor.print(motor_a.setpoint);
  Monitor.print("  feedback_a: ");
  Monitor.print(motor_a.filter_rpm);
  Monitor.print("  error_a: ");
  Monitor.print(motor_a.error);
  Monitor.print("  sumerror_a: ");
  Monitor.print(motor_a.sumerror);
  Monitor.print("  pwm_a: ");
  Monitor.print(motor_a.output);

  Monitor.print("  setpoint_b: ");
  Monitor.print(motor_b.setpoint);
  Monitor.print("  feedback_b: ");
  Monitor.print(motor_b.filter_rpm);
  Monitor.print("  error_b: ");
  Monitor.print(motor_b.error);
  Monitor.print("  sumerror_b: ");
  Monitor.print(motor_b.sumerror);
  Monitor.print("  pwm_b: ");
  Monitor.print(motor_b.output);

  Monitor.print("\n");

  // Monitor.print("  a: ");
  // Monitor.print(motor_a.rpm);
  // Monitor.print("  b: ");
  // Monitor.println(motor_b.rpm);
}
