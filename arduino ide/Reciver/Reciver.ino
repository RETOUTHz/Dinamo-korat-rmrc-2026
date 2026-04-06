  #include <esp_now.h>
#include <WiFi.h>
#include <esp_wifi.h>

// Structure example to receive data
// Must match the sender structure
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

union Uint162Byte {
  uint16_t value = 0;
  uint8_t asByte[2];
};

typedef struct struct_message {
  uint8_t frameHeader = '#';
  uint8_t deviceControl = 0;
  int16_t analogValue1 = 0;
  int16_t analogValue2 = 0;
  int16_t analogValue3 = 0;
  int16_t analogValue4 = 0;
  bool bitStatus = false;
  uint8_t frameEnd = '\n';
} struct_message;


// Create a struct_message called myData
struct_message RecieveData_Now;
uint8_t ReciverMac[6] = {0x3c, 0xdc, 0x75, 0x30, 0xec, 0xc4};
uint64_t previousTime = millis();
uint64_t prviouusTimeMac = millis();

void readMacAddress() {
  esp_err_t ret = esp_wifi_get_mac(WIFI_IF_STA, ReciverMac);
  if (ret == ESP_OK) {
    Serial.printf("%02x:%02x:%02x:%02x:%02x:%02x\n",
                  ReciverMac[0], ReciverMac[1], ReciverMac[2],
                  ReciverMac[3], ReciverMac[4], ReciverMac[5]);
  } else {
    Serial.println("Failed to read MAC address");
  }
}

// callback function that will be executed when data is received
void OnDataRecv(const uint8_t *mac, const uint8_t *incomingData, int len) {
  memcpy(&RecieveData_Now, incomingData, sizeof(RecieveData_Now));
  deviceControl.asByte = RecieveData_Now.deviceControl;

  Serial.print(RecieveData_Now.analogValue1);
  Serial.print("\t");
  Serial.print(RecieveData_Now.analogValue2);
  Serial.print("\t");
  Serial.print(RecieveData_Now.analogValue3);
  Serial.print("\t");
  Serial.print(RecieveData_Now.analogValue4);
  Serial.print("\t");
  Serial.print(deviceControl.asBit.bit0);
  Serial.print("\t");
  Serial.print(deviceControl.asBit.bit1);
  Serial.print("\t");
  Serial.print(deviceControl.asBit.bit2);
  Serial.print("\t");
  Serial.print(deviceControl.asBit.bit3);
  Serial.print("\t");
  Serial.print(deviceControl.asBit.bit4);
  Serial.print("\t");
  Serial.print(deviceControl.asBit.bit5);
  Serial.print("\n");
}

void write_UART() {
  Uint162Byte lx, ly, rx, ry;
  lx.value = RecieveData_Now.analogValue1;
  ly.value = RecieveData_Now.analogValue2;
  rx.value = RecieveData_Now.analogValue3;
  ry.value = RecieveData_Now.analogValue4;
  Serial1.write('#');
  Serial1.write(lx.asByte[0]);
  Serial1.write(lx.asByte[1]);
  Serial1.write(ly.asByte[0]);
  Serial1.write(ly.asByte[1]);
  Serial1.write(rx.asByte[0]);
  Serial1.write(rx.asByte[1]);
  Serial1.write(ry.asByte[0]);
  Serial1.write(ry.asByte[1]);
  Serial1.write(deviceControl.asByte);
  Serial1.write('\n');
}

void setup() {
  // Initialize Serial Monitor
  Serial.begin(9600);
  Serial1.begin(9600, SERIAL_8N1, 20, 21);

  // Set device as a Wi-Fi Station
  WiFi.mode(WIFI_STA);

  // Init ESP-NOW
  if (esp_now_init() != ESP_OK) {
    Serial.println("Error initializing ESP-NOW");
    return;
  }

  // Once ESPNow is successfully Init, we will register for recv CB to
  // get recv packer info
  esp_now_register_recv_cb(esp_now_recv_cb_t(OnDataRecv));
  readMacAddress();
}

void loop() {
  // write_UART();
  if (millis() - previousTime >= 10) {
    previousTime = millis();
    write_UART();
  }

  if (millis() - prviouusTimeMac >= 1000) {
    Serial.printf("My MacAddress:%02x:%02x:%02x:%02x:%02x:%02x\n",
                  ReciverMac[0], ReciverMac[1], ReciverMac[2],
                  ReciverMac[3], ReciverMac[4], ReciverMac[5]);

    prviouusTimeMac = millis() ; 
  }
}
