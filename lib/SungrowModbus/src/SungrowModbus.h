#pragma once

#include <Arduino.h>

#ifdef ESP32
#ifndef ESP32_C3
  #include <SPIFFS.h> 
#endif
  #include <ESPping.h>
  #include <HTTPClient.h>
  #include <AsyncTCP.h>
  //#include <ESPmDNS.h>
  #include <WiFi.h>
  #include <HTTPClient.h> 
  #include <Preferences.h>
#else
  #include <ESP8266WiFi.h>
  #include <ESP8266HTTPClient.h>
  #include <ESP8266mDNS.h>
#endif

#include "ModubusTCPClient/src/ModbusTCPClient.h"
#include "AsyncWebLog.h"

#ifdef DEBUG_PRINT
#define debug_begin(...) Serial.begin(__VA_ARGS__);
#define debug_print(...) Serial.print(__VA_ARGS__);
#define debug_write(...) Serial.write(__VA_ARGS__);
#define debug_println(...) Serial.println(__VA_ARGS__);
#define debug_printf(...) Serial.printf(__VA_ARGS__);
#else
#define debug_begin(...)
#define debug_print(...)
#define debug_printf(...)
#define debug_write(...)
#define debug_println(...)
#endif

#define WINET_S 1

// todo variable parameter in init function
#define MAX_OUTPUT_POWER 7000 

class SungrowModbus: private ModbusTCPClient
{
  
  private:
    IPAddress  _ip;
    WiFiClient _wificlient;
    bool       _ipInitok = false;
   
  protected:
    uint16_t _power_act1_w   = 0;
    uint16_t _power_act2_w   = 0;
    uint16_t _energy_day_kwh10 = 0;
    uint16_t _energy_total_kwh = 0;
    
  public:
  
  // not used with Wifi
  enum MODBUS_REGISTER
  {
    REG5000     = 50000
  };

  #ifdef WINET_S
  // working with WiNET-S

  // Input Register
  enum MODBUS_INPUT
  {
    IN_PWR_INSTALL   = 5000, // Power installed (kW *0.1)
    IN_5001          = 5001, // aktive Mode (OFF, Standby, ON ?)
    IN_ENE_DAY       = 5002, // Energy day    (kWh * 0.1)
    IN_ENE_TOTAL     = 5003, // Energy total  (kWh * 1)
    IN_TIME_NET      = 5005, // Time NET ON   (h)
    IN_TMP_INSIDE    = 5007, // Temp. Inside  (Celsius * 0.1)
    IN_PWR_ACT1      = 5008, // Power-NET     (kWh * 0.1)
    
    IN_5010          = 5010, // DC Volt MPPT1 (V *0.1)
    IN_5012          = 5012, // DC Volt MPPT2 (V *0.1)

    IN_5011          = 5011, // DC Cur. MPPT1 (A *0.1)
    IN_5013          = 5013, // DC Cur. MPPT2 (A *0.1)
    
    IN_PWR_IN        = 5016, // Tot. Inp. Power-PV (kWh * 0.1)
    
    IN_VOLT_L1       = 5018, // Volt Phase-L1 (V * 0.1)
    IN_VOLT_L2       = 5019, // Volt Phase-L2 (V * 0.1)   
    IN_VOLT_L3       = 5020, // Volt Phase-L3 (V * 0.1)
    IN_AMP_L1        = 5021, // Ampere Phase-L1 (A *0.1)
    IN_AMP_L2        = 5022, // Ampere Phase-L2 (A *0.1)
    IN_AMP_L3        = 5023, // Ampere Phase-L3 (A *0.1)

    IN_5030          = 5030, // AC power to grid (Watt)
    IN_5032          = 5032, // React. Power
    IN_5034          = 5034, // Power-Factor (*0.001)
    IN_5035          = 5035, // Grid Freq.  (Hz *0.1)
  };

  //  Holding Register (Read/Write)
  //  new: 20.8.2026 not implemented and testet !!!
  enum MODBUS_HOLDING
  {
    OUT_LIMIT_ACTIV     = 5200, // Power-Regulation (0xAA=enable, 0x55=open)
    OUT_LIMIT_PERSENT   = 5201, // Power-Limit-Persent  (%  *0.1) 
    OUT_LIMIT_WATT      = 5202 // Power-Limit-Watt     (W * 0.1)
  };

  #else
  // todo: not implemented
  #endif
  
   SungrowModbus(Client& clients) : ModbusTCPClient(clients) { };
   SungrowModbus() : SungrowModbus(_wificlient){};
   
   bool init(const char* sIP);
   bool poll();


   //int16_t readRegister(MODBUS_REGISTER reg);
   bool readInput(MODBUS_INPUT reg, uint16_t &val);
   virtual void readValues();

  uint16_t getPower_act1_w()    { return _power_act1_w;};
  uint16_t getPower_act2_w()    { return _power_act2_w;};

  uint16_t  getEnergy_day_wh()  { return _energy_day_kwh10 *100;};
  uint16_t  getEnergy_total_wh()  { return _energy_total_kwh;};
};

