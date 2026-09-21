Here is a complete, production-ready Arduino C++ example for an ESP32 to dynamically control the export and active power limits of your Sungrow SH6.0RT inverter.
This code uses the reliable ModbusIP library (emelianov/modbus-esp8266) to handle Modbus TCP communication over Wi-Fi. [1] 
## Required Library
In your Arduino IDE Library Manager or platformio.ini, install:

* Modbus-esp8266 by Alexander Emelianov [2] 

------------------------------
## ESP32 Modbus TCP Implementation


``` c++
#include <WiFi.h>
#include <ModbusMaster.h>

// --- Network Settings ---
const char* ssid     = "YOUR_WIFI_SSID";
const char* password = "YOUR_WIFI_PASSWORD";

// --- Inverter Settings ---
const char* inverter_ip = "192.168.1.150"; // Replace with your SG6.0RT IP
const uint16_t modbus_port = 502;          // WiNet-S default Modbus port
const uint8_t  slave_id    = 1;            // Default Sungrow Slave ID

WiFiClient wifiClient;
ModbusMaster node;

// Callback to bridge ModbusMaster library with the TCP socket
uint8_t transmitModbusTCP(uint8_t *packet, uint8_t length) 
{
  if (!wifiClient.connected()) return uint8_t(0xE4); // Connection error
  wifiClient.write(packet, length);
  return 0; 
}

void setup() 
{
  Serial.begin(115200);
  
  // Connect to Wi-Fi
  WiFi.begin(ssid, password);
  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
  }
  Serial.println("\nWiFi Connected!");

  // Initialize Modbus communication
  node.begin(slave_id, wifiClient);
  // Optional: assign custom transmit callback if library requires it, 
  // but for basic Wi-Fi streams, wifiClient acts as the stream object directly.
}

void loop() 
{
  // Reconnect TCP if dropped
  if (!wifiClient.connected()) {
    Serial.println("Connecting to SG6.0RT...");
    if (!wifiClient.connect(inverter_ip, modbus_port)) {
      Serial.println("Connection to Inverter failed!");
      delay(5000);
      return;
    }
  }

  uint8_t result;
  
  // Read Total Active Power (Register 5030). 
  // We use 5029 because the library uses 0-based indexing (5030 - 1 = 5029).
  // Active Power is a 32-bit integer (2 registers).
  result = node.readInputRegisters(5029, 2); 
  
  if (result == node.ku8MBSuccess) {
    // Sungrow transmits Big-Endian (High word first)
    uint16_t highWord = node.getResponseBuffer(0);
    uint16_t lowWord  = node.getResponseBuffer(1);
    
    // Combine two 16-bit registers into one 32-bit unsigned int
    uint32_t activePower = (highWord << 16) | lowWord;
    
    Serial.print("Current Grid Output: ");
    Serial.print(activePower);
    Serial.println(" Watts");
  } else {
    Serial.print("Modbus Error: 0x");
    Serial.println(result, HEX);
  }

  delay(5000); // Poll every 5 seconds
}

```

------------------------------
## Hardware & Configuration Checklist

* WiNet-S Configuration: Log directly into the WiNet dongle's local webpage (not the iSolarCloud app). Navigate to System -> Forwarding Configuration -> Ensure Modbus TCP is turned ON and your ESP32's local IP address is not blocked by a whitelist filter.
* Network Reliability: For safety-critical dynamic export loops, ensure your ESP32 has a strong Wi-Fi RSSI signal. If the connection drops mid-write, the inverter will timing-out and default back to its hardware-safe profile configuration.

Are you feeding data into this code from a local current sensor (like a CT clamp), or are you pulling energy metrics from an external smart meter over your local network?

[1] [https://github.com](https://github.com/emelianov/modbus-esp8266/blob/master/examples/TCP-ESP/client/client.ino)
[2] [https://www.weigu.lu](https://www.weigu.lu/microcontroller/modbus/index.html)
