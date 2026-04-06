#include <esp_now.h>
#include <WiFi.h>

#define JOY_LX 0
#define JOY_LY 1
#define JOY_LSW 6

#define JOY_RX 2
#define JOY_RY 3
#define JOY_RSW 4

#define BLACK_SW 8

#define WHITE_SW 7

#define RED_SW 9

#define YELLOW_SW 10

// REPLACE WITH YOUR RECEIVER MAC Address
// 88:56:a6:77:07:7c
uint8_t broadcastAddress[] = { 0x88, 0x56, 0xA6, 0x5C, 0x6E, 0x08 };
// uint8_t broadcastAddress[] = { 0x3c, 0xdc, 0x75, 0x30, 0xec, 0xc4 }; // 02
// uint8_t broadcastAddress[] = { 0x3c, 0xdc, 0x75, 0x30, 0xed, 0x2c }; // 05
// uint8_t broadcastAddress[] = { 0x08, 0x92, 0x72, 0x23, 0xca, 0x40 }; // 04

// Structure example to send data
// Must match the receiver structure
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
struct_message TransmitData_Now;

esp_now_peer_info_t peerInfo;

// callback when data is sent
void OnDataSent(const uint8_t *mac_addr, esp_now_send_status_t status) {
  Serial.print("\r\nLast Packet Send Status:\t");
  Serial.println(status == ESP_NOW_SEND_SUCCESS ? "Delivery Success" : "Delivery Fail");
}

void setup() {
  // Init Serial Monitor
  Serial.begin(115200);

  pinMode(JOY_LX, INPUT);
  pinMode(JOY_LY, INPUT);
  pinMode(JOY_LSW, INPUT_PULLUP);

  pinMode(JOY_RX, INPUT);
  pinMode(JOY_RY, INPUT);
  pinMode(JOY_RSW, INPUT_PULLUP);

  pinMode(BLACK_SW, INPUT_PULLUP);

  pinMode(WHITE_SW, INPUT_PULLUP);

  pinMode(RED_SW, INPUT_PULLUP);

  pinMode(YELLOW_SW, INPUT_PULLUP);

  // Set device as a Wi-Fi Station
  WiFi.mode(WIFI_STA);

  // Init ESP-NOW
  if (esp_now_init() != ESP_OK) {
    Serial.println("Error initializing ESP-NOW");
    return;
  }

  // Once ESPNow is successfully Init, we will register for Send CB to
  // get the status of Trasnmitted packet
  esp_now_register_send_cb(esp_now_send_cb_t(OnDataSent));

  // Register peer
  memcpy(peerInfo.peer_addr, broadcastAddress, 6);
  peerInfo.channel = 0;
  peerInfo.encrypt = false;

  // Add peer
  if (esp_now_add_peer(&peerInfo) != ESP_OK) {
    Serial.println("Failed to add peer");
    return;
  }
}

void loop() {
  // Set values to send
  TransmitData_Now.analogValue1 = analogRead(JOY_LX);
  TransmitData_Now.analogValue2 = analogRead(JOY_LY);
  TransmitData_Now.analogValue3 = analogRead(JOY_RX);
  TransmitData_Now.analogValue4 = analogRead(JOY_RY);
  deviceControl.asBit.bit0 = digitalRead(RED_SW);
  deviceControl.asBit.bit1 = digitalRead(YELLOW_SW);
  deviceControl.asBit.bit2 = digitalRead(WHITE_SW);
  deviceControl.asBit.bit3 = digitalRead(BLACK_SW);

  deviceControl.asBit.bit4 = digitalRead(JOY_LSW);
  deviceControl.asBit.bit5 = digitalRead(JOY_RSW);
  deviceControl.asBit.bit6 = false;
  deviceControl.asBit.bit7 = false;
  TransmitData_Now.deviceControl = deviceControl.asByte;

  // Send message via ESP-NOW
  esp_err_t result = esp_now_send(broadcastAddress, (uint8_t *)&TransmitData_Now, sizeof(TransmitData_Now));

  if (result == ESP_OK) {
    Serial.println("Sent with success");
  } else {
    Serial.println("Error sending the data");
  }
  delay(50);
}
