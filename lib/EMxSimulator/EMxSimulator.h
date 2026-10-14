#ifndef EMX_SIM_H
#define EMX_SIM_H

#include <Arduino.h>


#ifdef ESP32
#ifndef ESP32_C3
  #include <SPIFFS.h> 
#endif
  #include <HTTPClient.h>
  #include <AsyncTCP.h>
  //#include <ESPmDNS.h>
  #include <WiFi.h>
  #include <HTTPClient.h> 
  #include <Preferences.h>
#else
  #include <ESP8266WiFi.h>
  #include <ESP8266HTTPClient.h>
  //#include <ESP8266mDNS.h>
#endif

#include <WiFiUdp.h>
#include "ArduinoJson.h"

#ifdef WEB_APP
#include "AsyncWebLog.h" // for logging in Webbroweser
#endif

//#define EM1_HTTP_SIMULATION
//#define EM1_UDP_SIMULATION 1

//#define EM3_HTTP_SIMULATION
//#define EM3_UDP_SIMULATION

#ifdef EM1_UDP_SIMULATION
#define EMX_UDP_PORT 2223 // Shelly EM-50 (single phase) 
#else
#define EMX_UDP_PORT 1010 // Shelly 3M 120A
#endif

#define MAX_REQUEST_COUNT 100

class EMxSimulator
{
  private:  
    //byte* httpGETRequest(const char* http_url);
    
    // Helper Functions
    double round2(double value);
    void rpcWrapper();
    void setPowerData(int32_t totalPower);
    void setEnergyData(double totalEnergyGridSupply, double totalEnergyGridFeedIn);
    void parseUdpRPC();

    enum RequestType
    {
      GET_NO_REQUEST = 0,
      GET_STATUS,
      GET_DEVICEINFO,
      GET_CONFIG
    };
    RequestType lastRequest = RequestType::GET_NO_REQUEST;

    IPAddress     remote_addr;
    uint16_t      remote_port;

    unsigned long pollRateMsec  = 1500; 
    unsigned long pollTimerMsec = 0; 
    String        serJsonResponse;
    double        filterFactor;
    uint16_t     udpRequestCount = 0xffff; // increment at getPowerData, reset at parseUdpRPC

   const uint8_t defaultVoltage = 230;
   const uint8_t defaultFrequency = 50;
   const uint8_t defaultPowerFactor = 1;

   struct PowerData {
     double current;
     double voltage;
     double power_raw;
     double power_filterfactor;
     double apparentPower;
     double powerFactor;
     double frequency;
   };

   struct EnergyData {
    double gridfeedin;
    double consumption;
   };

   PowerData TotalPower;    
   PowerData PhasePower[3];
   EnergyData PhaseEnergy[3];
  
    void EM1GetDeviceInfo();
    void EM1GetStatus();
    void EM1GetConfig();
    
   char shelly_fw_id[32] = "20241011-114455/1.4.4-g6d2a586";
   char shelly_mac[13]   = "30aea48fdf30";
   char shelly_gen[2]    = "2";
   int  rpcId = 1;
   char rpcUser[20] = "user_1";
  #ifdef EM1_UDP_SIMULATION
   char shelly_name[26] = "shellyproem1-30aea48fdf30";
  #else 
   char shelly_name[26] = "shellypro3em-30aea48fdf30";
  #endif

  protected:
    WiFiUDP    _UdpRPC;
    uint udpPort = EMX_UDP_PORT;
#ifdef ESP32
#define UDPPRINT print
#else
#define UDPPRINT write
#endif


#if (defined EM1_HTTP_SIMULATION) || (defined EM3_HTTP_SIMULATION)
WiFiClient _wificlient;
#endif

  public:
    EMxSimulator() {};
    ~EMxSimulator () {};
   bool init(uint16_t port, float filterfactor=0.5, uint16_t pollRateSec=3);
   void loop();
   void sendUdpRPC();
   bool setData_AllPhase(int32_t watt, double grindIn, double grindOut);
   void setFilterFactor(double ffac) { filterFactor = ffac;};
   inline void setPollRateSec(uint16_t pollRateSec) {pollRateMsec = (unsigned long) (pollRateSec * (unsigned long)1000U);};

   bool getRequestTimeout();
};

#endif

