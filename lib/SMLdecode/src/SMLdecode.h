#pragma once

#include <Arduino.h>

#ifdef ESP32
#ifdef ESP32_C3
  #include <FS.h>
  #include <LittleFS.h>
#else
  #include <FS.h>
  #include <LittleFS.h>
  #include <SPIFFS.h> 
#endif
  #include <HTTPClient.h>
  #include <AsyncTCP.h>
  #include <ESPmDNS.h>
  #include <WiFi.h>
  #include <HTTPClient.h> 
  #include <Preferences.h>
#else
  #include <ESP8266WiFi.h>
  #include <ESP8266HTTPClient.h>
  #include <ESP8266mDNS.h>
  //#include "TasmotaSerial.h"
#endif


#include "AsyncWebLog.h"

#if defined SML_TASMOTA || defined SML_ECOTRACKER 
#include "ArduinoJson.h"
#endif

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

class SMLdecode
{
  private:
    enum { SMLPAYLOADMAXSIZE = 800 }; // for raw SML message ... could be smaller if TASMOTA json is read
    enum { MAXTIMEOUTCOUNT   = 50};
    byte smlpayload[SMLPAYLOADMAXSIZE] {0}; 
    uint smlpayload_count = 0;
    bool smlStartDecode = false;
    unsigned long timeout_count = 0;

    byte* httpGETRequest(const char* http_url);
    bool decodePayload(uint32_t &retval, byte * payload, const byte* smlcode, uint smlsize,  uint offset);
   
  protected:
    int16_t _watt = 0;
    double _inputkWh   = 0.0;
    double _outputkWh  = 0.0;

    String _url = "";
    String _passw = "";
    String _usern = "";
    WiFiClient _wificlient;
 
  
  public:
    SMLdecode() {};
    ~SMLdecode () {};
#ifdef SML_SERIAL
  bool init(uint8_t rx_GPIO, unsigned long baud=9600U, unsigned long config=SERIAL_8N1);
#else
   bool init(const char* url, const char* user="", const char* pass="");
#endif

   bool read();
   //char* readStatus();
   inline int16_t getWatt() {return _watt;};
   inline double getInputkWh() {return _inputkWh;};
   inline double getOutputkWh() {return _outputkWh;};
   inline bool getRequestTimeout() {if (timeout_count > MAXTIMEOUTCOUNT) {return true;}else{return false;}};

};
