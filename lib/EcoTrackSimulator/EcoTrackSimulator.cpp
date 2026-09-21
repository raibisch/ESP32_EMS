//*****************************************************
// Simulate everhome EcoTracker as CT-Device for Mastek
// Testet with:
// Marstek Venus V3 Firmware V139 CT-Device: 'EcoTracker(Beta)'
// 
// until now only tested with ESP32 
//****************************************************

/* API:
GET:
---
GET http://${EcoTrackerIP}/v1/json HTTP/1.1
HTTP/1.1 200 OK

Response:
--------
Content-Type: application/json
{
"power": 125,
"powerAvg": 100,
"powerPhase1": 50,
"powerPhase2": 50,
"powerPhase3": 25,
"energyCounterIn": 145000,
"energyCounterInT1": 100000,
"energyCounterInT2": 45000,
"energyCounterOut": 4500,
}
*/

#include "EcoTrackSimulator.h"


 /// @brief build json message (called at webserver request)
 /// @return json message as String
 String EcoTrackSimulator::getJsonData_AllPhase()
 {
    _requestCount = 0;
    debug_printf      ("[ECOT] P:%d\r\n", _watt);
    AsyncWebLog.printf("[ECOT] P:%d\r\n", _watt);
    // {\"power\":" + s(0cpwr) + ",\"powerAvg\":" + s(0cpwr) + ",\"energyCounterIn\":" + s(0sml[2]*1000) + ",\"energyCounterOut\":" + s(0sml[3]*1000) + "}"
    String sFetch = "{\"power\":";
    sFetch += _watt;
    sFetch += ",\"powerAvg\":";
    sFetch += _watt_avg;
    sFetch += ",\"energyCounterIn\":";
    sFetch += _WhIn;
    sFetch += ",\"energyCounterOut\":";
    sFetch += _WhOut;
    sFetch += "}";
   return sFetch;
 }


 // @brief build json message (called at webserver request)
 /// @return json message as String
 String EcoTrackSimulator::getJsonData_FakeNoPV(int32_t pvwatt)
 {
    int fakewatt = _watt;
    if ((pvwatt > 100) && (_watt < -200))
    {
      fakewatt = _watt + pvwatt;
    }

    _requestCount = 0;   
    debug_printf      ("[ETRAC] P:%d\r\n", _watt);
    AsyncWebLog.printf("[ETRAC] P:%d\r\n", _watt);
    // {\"power\":" + s(0cpwr) + ",\"powerAvg\":" + s(0cpwr) + ",\"energyCounterIn\":" + s(0sml[2]*1000) + ",\"energyCounterOut\":" + s(0sml[3]*1000) + "}"
    String sFetch = "{\"power\":";
    sFetch += fakewatt;
    sFetch += ",\"powerAvg\":";
    sFetch += fakewatt;
    sFetch += ",\"energyCounterIn\":";
    sFetch += _WhIn;
    sFetch += ",\"energyCounterOut\":";
    sFetch += _WhOut;
    sFetch += "}";
   return sFetch;
 }

/// @brief set values (sum of all phases)
/// @param watt 
/// @param kwhIn 
/// @param kwhOut 
/// @return true
bool EcoTrackSimulator::setData_AllPhase(int32_t watt, double kwhIn, double kwhOut)
{ 
   _watt =     (int)watt;
  _watt_avg = (int)((watt +_watt_old) / 2.0);
  _watt_old = (int)_watt;

  _WhIn = (uint)(kwhIn  *1000);
  _WhOut= (uint)(kwhOut *1000); 
  _requestCount++;
  return true;
}

/// @brief Test Timeout for equests from MARSTEK
/// @return 0=ok 1=no UDP request from MARSTEK
bool EcoTrackSimulator::getRequestTimeout()
{
  //debug_printf("[EMx] udpRequestCount:%d\r\n", udpRequestCount);
  {if (_requestCount > 50){return true;}else{return false;}}
}


/// @brief Start EcoTracker Simulation
/// filterfactor: filter for Watt
/// setMDNS: we need MDNS only for Marstek (false save code and RAM resources)
void EcoTrackSimulator::begin(float filterFactor, bool setMDNS, const char* baseNameMDNS)
{
  _filterFactor = filterFactor;

// Set up mDNS responder 
if (setMDNS==true)
{
  //String baseName = "ecoctracker-01";
  if (!MDNS.begin(baseNameMDNS))
  {
    debug_println("Error setting up MDNS responder!");
  }

#ifdef ESP32
  MDNS.addService("_http", "_tcp", 80);
  MDNS.addService("_everhome","_tcp",80);
  //wird nicht gebraucht !
  mdns_txt_item_t serviceTxtData[4] = 
  {
    { "fw_id", "V1.0"},
    { "arch", "ESP32" },
    { "id", baseNameMDNS },
    { "by", "raibisch.de"}
  };
  
  mdns_service_instance_name_set("_http", "_tcp", baseNameMDNS);
  mdns_service_txt_set("_http", "_tcp", serviceTxtData, 4);

  mdns_service_instance_name_set("_everhome", "_tcp", baseNameMDNS);
  //mdns_service_txt_set("_everhome", "_tcp", serviceTxtData, 4);

#else
  MDNS.addService(0, "_http", "_tcp", 80);
  MDNS.addService(0, "_everhome", "_tcp", 80);
#endif
} // end setMDNS
  debug_println("EcoTracker mDNS started");
 
}

