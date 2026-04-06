union Uint162Byte {
  uint16_t value = 0;
  uint8_t asByte[2];
} Rx, Ry, Lx, Ly;

union Bit2Byte {
  struct {
    unsigned int bit0 : 1;
    unsigned int bit1 : 1;
    unsigned int bit2 : 1;
    unsigned int bit3 : 1;
    unsigned int bit4 : 1;
    unsigned int bit5 : 1;
    unsigned int bit6 : 1;
    unsigned int bit7 : 1;
  } asBit;
  uint8_t asByte = 0;
} deviceControl;

typedef struct
{
  int8_t Lx = 0;
  int8_t Ly = 0;
  int8_t Rx = 0;
  int8_t Ry = 0;
  bool L1 = 0;
  bool L2 = 0;
  bool L3 = 0;
  bool R1 = 0;
  bool R2 = 0;
  bool R3 = 0;
} JOY;

extern JOY joy;

uint8_t data_buffer[11] = {};
int count = 0;

void read_ESPNow() {
  while (Serial.available()) {
    uint8_t info = Serial.read();
    if (info == '#') {
      count = 0;
    }
    data_buffer[count] = info;
    // Monitor.println(int(Serial.read())) ;
    // data[count] = Serial.read() ;
    count++;
  }

  if (data_buffer[0] == '#' && data_buffer[10] == '\n') {
    Lx.asByte[0] = data_buffer[1];
    Lx.asByte[1] = data_buffer[2];
    Ly.asByte[0] = data_buffer[3];
    Ly.asByte[1] = data_buffer[4];
    Rx.asByte[0] = data_buffer[5];
    Rx.asByte[1] = data_buffer[6];
    Ry.asByte[0] = data_buffer[7];
    Ry.asByte[1] = data_buffer[8];
    deviceControl.asByte = data_buffer[9];
  } else {
    // Monitor.println("Cannot unpack data");
  }

  joy.Lx = map(Lx.value, 0, 4095, -127, 127);
  joy.Lx = (abs(joy.Lx) <= 15) ? 0 : joy.Lx;
  joy.Ly = map(Ly.value, 0, 4095, -127, 127);
  joy.Ly = (abs(joy.Ly) <= 15) ? 0 : joy.Ly;
  joy.Rx = map(Rx.value, 4095, 0, -127, 127);
  joy.Rx = (abs(joy.Rx) <= 45) ? 0 : joy.Rx;
  joy.Ry = map(Ry.value, 4095, 0, -127, 127);
  joy.Ry = (abs(joy.Ry) <= 15) ? 0 : joy.Ry;
  joy.L1 = deviceControl.asBit.bit2;
  joy.L2 = deviceControl.asBit.bit0;
  joy.L3 = deviceControl.asBit.bit4;
  joy.R1 = deviceControl.asBit.bit3;
  joy.R2 = deviceControl.asBit.bit1;
  joy.R3 = deviceControl.asBit.bit5;
}

void joy_debug() {
  Monitor.print(joy.Lx);
  Monitor.print("\t");
  Monitor.print(joy.Ly);
  Monitor.print("\t");
  Monitor.print(joy.Rx);
  Monitor.print("\t");
  Monitor.print(joy.Ry);
  Monitor.print("\t");
  Monitor.print(joy.L1);
  Monitor.print("\t");
  Monitor.print(joy.L2);
  Monitor.print("\t");
  Monitor.print(joy.L3);
  Monitor.print("\t");
  Monitor.print(joy.R1);
  Monitor.print("\t");
  Monitor.print(joy.R2);
  Monitor.print("\t");
  Monitor.print(joy.R3);
  Monitor.print("\n");
}