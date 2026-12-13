#include <Arduino.h>
// Build in libs
#include <Esp.h>
#include <FS.h>    
#include <base64.h>  

           
#ifdef ESP32
#ifdef ESP32_C3
  #include <HTTPClient.h>
  #include <AsyncTCP.h>
  #include <ESPmDNS.h>
  #include <WiFi.h>
  #include <HTTPClient.h> 
  #include <Preferences.h>
  #include "soc/soc.h"
#include "soc/rtc_cntl_reg.h"

#else
  #include "soc/soc.h"
  #include "soc/rtc_cntl_reg.h"  
  #include "esp_rom_gpio.h"
  #include "esp_pm.h"        // power-management
  #include "esp_check.h"     // ESP IDF error handling

 
  #include <HTTPClient.h>
  #include <AsyncTCP.h>
  #include <ESPmDNS.h>
  #include <WiFi.h>
  #include <HTTPClient.h> 
  #include <Preferences.h>
  #include <ESPping.h>
#endif
#else
  #include <ESP8266WiFi.h>
  #include <ESP8266HTTPClient.h>
  #include <ESP8266mDNS.h>
#endif
                 
#include <ESPAsyncWebServer.h>         

#ifdef DISPLAY_OLED
#include <U8g2lib.h>
#endif

// my libs
#include "FileVarStore.h"
#include "AsyncWebLog.h"
#include "AsyncWebOTA.h"
#include "ESP32ntp.h"
#include "XPString.h"
#include "AsyncWebApp.h"

// mylibs for actual program
#include "SMLdecode.h"
#include "EMxSimulator.h"
#include "MarstekAPI.h"
#include "EcoTrackSimulator.h"
#include "SungrowModbus.h"
#include "SmartGrid.h"

// special for S2 and S4
#if defined ESP_S2_MINI || ESP_S3_ZERO
#include "driver/temp_sensor.h"
#endif

#ifdef M5_COREINK
#include "m5coreink.h"
#endif

#ifdef ESP32_DEVKIT1
#pragma message("Info : ESP32_DEVKIT")
#define LED_GPIO 2
#endif

#ifdef ESP32_S2_MINI
#pragma message("Info : ESP32_S2_MINI")
#define LED_GPIO LED_BUILTIN    
#endif

#ifdef ESP32_S3_ZERO
 #pragma message("Info : ESP32_S3_ZERO")
 #define NEOPIXEL 21
#endif


#ifdef ESP32_S3_DEVKIT
 #pragma message("Info : ESP32_S3_DEVKIT")
 //#define NEOPIXEL 48
#endif


#ifdef ESP32_C3_SUPERMINI
 #pragma message("Info : ESP32_S3_DEVKIT")
 #define LED_GPIO 8
#endif

// todo 
char spinners[] = "|/-\\";


const char* SYS_Version = "V 1.1.1";
const char* SYS_CompileTime =  __DATE__;
static String  SYS_IP = "0.0.0.0";

#ifdef WEB_APP
// internal Webserver                                
AsyncWebServer webserver(80);
#endif

#if defined SML_TIBBER || defined SML_TASMOTA || defined SML_SERIAL || defined SML_ECOTRACKER
SMLdecode smldecoder;
#endif

#if (defined EM1_UDP_SIMULATION) 
EMxSimulator shellyEMx;
#endif

#ifdef ECOTRACK_SIMULATION
EcoTrackSimulator ecotrack;
#endif

#ifdef MARSTEK_API
MarstekAPI marstek;
#endif

#ifdef SUNGROW_MODBUS
SungrowModbus sungrowModbus;
#endif



#define HTTP_TIMEOUT 500

// fetch String;
String sFetch;

// ntp client
const char* TimeServerLocal = "192.168.2.1";
const char* TimeServer      = "europe.pool.ntp.org";
const char* TimeZone        = "CET-1CEST,M3.5.0,M10.5.0/3";       // Central Europe
ESP32ntp ntpclient;


 

// Test Wifi STA-Mode at init
bool isSTA_MODE = true;  // false = AP-Mode
     

#if defined ESP32_S3_ZERO || defined ESP32_S3_DEVKIT
static char neopixel_color = 'w';
#define  setcolor(...) neopixel_color = __VA_ARGS__
#else
#define setcolor(...)
#endif


// now set in platformio.ini
//#define DEBUG_PRINT 1   
#ifdef DEBUG_PRINT
#pragma message("Info : DEBUG_PRINT=1")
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


// ---- EEPROM Simulation to save Values over Reset and Poweroff-------
Preferences hist;
int histRestartCount;

/// @brief  init EEPROM Simulation (Preferences)
void inline initHistory()
{
   hist.begin("history", false); // use history
   histRestartCount = hist.getInt("restart",0);
}


#define NEW_RGBLEDWRITE

/// @brief  set builtin LED
/// @param i = HIGH / LOW
inline void setLED(uint8_t i)
{
#if defined ESP32_S3_ZERO || defined ESP32_S3_DEVKIT
if (i==0)
 {  
    //rgbLedWrite(NEOPIXEL,0,0,0); // off
    neopixelWrite(NEOPIXEL,0,0,0);
 }
 else
 {
    switch (neopixel_color)
    {
    case 'r': 
      //rgbLedWrite(NEOPIXEL,4,0,0);
      neopixelWrite(NEOPIXEL,4,0,0); // red
      break;
    case 'g':
      //rgbLedWrite(NEOPIXEL,0,2,0);
      neopixelWrite(NEOPIXEL,0,2,0); // green
      break;
    case 'b':
      //rgbLedWrite(NEOPIXEL,0,0,2);
      neopixelWrite(NEOPIXEL,0,0,2); // blue
      break;
    case 'y':
      //rgbLedWrite(NEOPIXEL,2,1,0);
      neopixelWrite(NEOPIXEL,2,1,0); // yellow
      break;
    case 'w':
      //rgbLedWrite(NEOPIXEL,2,2,2);
      neopixelWrite(NEOPIXEL,2,2,2); // white
      break;
    default:
       break;
    }
 }
#else
 digitalWrite(LED_GPIO, i);
#endif
}


uint8_t blnk=0;
/// @brief  blink LED
static void blinkLED()
{
  blnk = !blnk;
  setLED(blnk);
}

////////////////////////////////////////////
/// @brief init builtin LED
////////////////////////////////////////////
inline void initLED()
{
 #if defined ESP32_S3_ZERO || defined ESP32_S3_DEVKIT
  neopixel_color='w'; 
#else
  pinMode(LED_GPIO, OUTPUT);
  digitalWrite(LED_GPIO, HIGH);
#endif
  setcolor('w'); //white
  setLED(1);
}

void inline initSPIFFS()
{
  debug_println("*** SPIFFS.begin");
  delay(300);
  if (!myFS.begin())  {
   debug_println("*** ERROR: SPIFFS Mount failed");
  } 
  else  {
   debug_println("* INFO: SPIFFS Mount succesfull");
  }
}
 

//////////////////////////////////////////////////////
/// @brief  expand Class "FileVarStore" with variables
//////////////////////////////////////////////////////
class VarStore final: public FileVarStore 
{
 public:  
  // Device-Parameter
   String varDEVICE_s_name  = "SH-EMS";
  // Wifi-Parameter
   String varWIFI_s_mode    = "AP"; // STA=client connect with Router,  AP=Access-Point-Mode (needs no router)
   String varWIFI_s_password= "";
   String varWIFI_s_ssid    = "aphome-ems";
#if defined SML_TASMOTA || defined SML_TIBBER || defined SML_ECOTRACKER
   String varSML_s_url      = "";
   String varSML_s_user     = "";
   String varSML_s_password = "";
#endif
#if (defined EM1_UDP_SIMULATION) || (defined EM3_UDP_SIMULATION) 
   uint16_t varEMX_i_port = 2223;
#endif
#if (defined EM1_UDP_SIMULATION) || (defined EM3_UDP_SIMULATION)  || (defined ECOTRACK_SIMULATION)
   float    varEMX_f_filterfactor; 
   int      varEMX_i_pollsec;
#endif
#ifdef MARSTEK_API
    int varMARSTEKAPI_i_port;
    String varMARSTEKAPI_s_url;
    uint varMARSTEKAPI_i_pollsec;
#endif
#ifdef SUNGROW_MODBUS
   String varSungrow_s_url;
#endif
#ifdef CALC_HOUR_PV
   float  varPV_f_factor   = 0.01;
   String varPV_s_urlapi   = "latitude=49.873&longitude=8.961&tilt=9&azimuth=40";
#endif
#ifdef SG_READY
   String varSG1_s_rule1     = "00,00,1,0,FIX"; // start_hour, stop_hour, val1, val2, rulemode ("FIX, "EPEX_LOWHOUR", "EPEX_HIGHHOUR", "EPEX_HIGHLIMIT" EPEX_LOWLIMIT)
   String varSG1_s_rule2     = "00,00,1,0,FIX";
   String varSG1_s_rule3     = "00,00,1.0,FIX";
   String varSG1_s_rule4     = "00,00,1,0,FIX";
   String varSG1_s_rule5     = "00,00,1,0,FIX";
   String varSG1_s_rule6     = "00,00,1,0,FIX";
   String varSG1_s_rule7     = "00,00,1,0,FIX";
   String varSG1_s_rule8     = "00,00,1,0,FIX";

   String varSG2_s_rule1     = "00,00,1,0,FIX"; // start_hour, stop_hour, val1, val2, rulemode ("FIX, "EPEX_LOWHOUR", "EPEX_HIGHHOUR", "EPEX_HIGHLIMIT" EPEX_LOWLIMIT)
   String varSG2_s_rule2     = "00,00,1,0,FIX";
   String varSG2_s_rule3     = "00,00,1.0,FIX";
   String varSG2_s_rule4     = "00,00,1,0,FIX";
   String varSG2_s_rule5     = "00,00,1,0,FIX";
   String varSG2_s_rule6     = "00,00,1,0,FIX";
   String varSG2_s_rule7     = "00,00,1,0,FIX";
   String varSG2_s_rule8     = "00,00,1,0,FIX";

   String varBAT_s_rule1     = "00,00,1,0,FIX"; // start_hour, stop_hour, val1, val2, rulemode ("FIX, "EPEX_LOWHOUR", "EPEX_HIGHHOUR", "EPEX_HIGHLIMIT" EPEX_LOWLIMIT)
   String varBAT_s_rule2     = "00,00,1,0,FIX";
   String varBAT_s_rule3     = "00,00,1.0,FIX";
   String varBAT_s_rule4     = "00,00,1,0,FIX";
   String varBAT_s_rule5     = "00,00,1,0,FIX";
   String varBAT_s_rule6     = "00,00,1,0,FIX";
   String varBAT_s_rule7     = "00,00,1,0,FIX";
   String varBAT_s_rule8     = "00,00,1,0,FIX";

   String varSG1_s_url       = "";
   String varSG2_s_url       = "";


   String varSG1_s_sg1       = "";        //  http://192.168.2.137/cm?cmnd=Backlog%20Power1%200%3BPower2%200   Tasmota Relais1=on, Relais2=off (replace % with & in config) switch Relais 1 and Relais 2     
   String varSG1_s_sg2       = "";        //  http://192.168.2.137/cm?cmnd=Power1%201 Tasmota Relais1 1 on    (replace % with & in config)
   String varSG1_s_sg3       = "";        //  http://192.168.2.137/cm?cmnd=Power1%200 Tasmota Relais1 2 off   ("                             ")
   String varSG1_s_sg4       = "";        //  http://192.168.2.137/cm?cmnd=Backlog%20Power1%201%3BPower2%200   Tasmota Relais1=on, Relais2=off (replace % with & in config) switch Relais 1 and Relais 2 

   String varSG2_s_sg1       = "";        //  http://192.168.2.137/cm?cmnd=Backlog%20Power1%200%3BPower2%200   Tasmota Relais1=on, Relais2=off (replace % with & in config) switch Relais 1 and Relais 2     
   String varSG2_s_sg2       = "";        //  http://192.168.2.137/cm?cmnd=Power1%201 Tasmota Relais1 1 on    (replace % with & in config)
   String varSG2_s_sg3       = "";        //  http://192.168.2.137/cm?cmnd=Power1%200 Tasmota Relais1 2 off   ("                             ")
   String varSG2_s_sg4       = "";        //  http://192.168.2.137/cm?cmnd=Backlog%20Power1%201%3BPower2%200   Tasmota Relais1=on, Relais2=off (replace % with & in config) switch Relais 1 and Relais 2 


#endif

#ifdef CALC_HOUR_ENERGYPRICE
   float varCOST_f_fix     = 16.001;
#endif


 protected:
   void GetVariables() 
   {
     varDEVICE_s_name      = GetVarString(GETVARNAME(varDEVICE_s_name));
     varWIFI_s_mode        = GetVarString(GETVARNAME(varWIFI_s_mode)); //STA or AP
     varWIFI_s_password    = GetVarString(GETVARNAME(varWIFI_s_password));
     varWIFI_s_ssid        = GetVarString(GETVARNAME(varWIFI_s_ssid));
#if defined SML_TASMOTA ||  defined SML_TIBBER || defined SML_ECOTRACKER
     varSML_s_url          = GetVarString(GETVARNAME(varSML_s_url));
     varSML_s_password     = GetVarString(GETVARNAME(varSML_s_password));
     varSML_s_user         = GetVarString(GETVARNAME(varSML_s_user));
#endif
#if (defined EM1_UDP_SIMULATION) || (defined EM3_UDP_SIMULATION)
     varEMX_i_port         = (uint16_t)GetVarInt(GETVARNAME(varEMX_i_port),2223);
     varEMX_f_filterfactor = GetVarFloat(GETVARNAME(varEMX_f_filterfactor), 0.5); 
     varEMX_i_pollsec      = GetVarInt(GETVARNAME(varEMX_i_pollsec),3);
     shellyEMx.setPollRateSec(varEMX_i_pollsec);
     shellyEMx.setFilterFactor(varEMX_f_filterfactor);
#endif
#ifdef MARSTEK_API
     varMARSTEKAPI_s_url     = GetVarString(GETVARNAME(varMARSTEKAPI_s_url), "192.168.2.95");
     varMARSTEKAPI_i_port    = GetVarInt(GETVARNAME(varMARSTEKAPI_i_port),30000);
     varMARSTEKAPI_i_pollsec = GetVarInt(GETVARNAME(varMARSTEKAPI_i_pollsec),2);
     marstek.setPollRateSec(varMARSTEKAPI_i_pollsec);
#endif
#ifdef SUNGROW_MODBUS
       varSungrow_s_url    = GetVarString(GETVARNAME(varSungrow_s_url), "192.168.2.155");
#endif
#ifdef CALC_HOUR_PV
      varPV_f_factor        = GetVarFloat(GETVARNAME(varPV_f_factor),0.1);
      varPV_s_urlapi        = GetVarString(GETVARNAME(varPV_s_urlapi), "latitude=49.0&longitude=9.0&tilt=9&azimuth=12");
#endif
#ifdef SG_READY
    
     varSG1_s_rule1        = GetVarString(GETVARNAME(varSG1_s_rule1));
     varSG1_s_rule2        = GetVarString(GETVARNAME(varSG1_s_rule2));
     varSG1_s_rule3        = GetVarString(GETVARNAME(varSG1_s_rule3));
     varSG1_s_rule4        = GetVarString(GETVARNAME(varSG1_s_rule4));
     varSG1_s_rule5        = GetVarString(GETVARNAME(varSG1_s_rule5));
     varSG1_s_rule6        = GetVarString(GETVARNAME(varSG1_s_rule6));
     varSG1_s_rule7        = GetVarString(GETVARNAME(varSG1_s_rule7));
     varSG1_s_rule8        = GetVarString(GETVARNAME(varSG1_s_rule8));

     varSG2_s_rule1        = GetVarString(GETVARNAME(varSG2_s_rule1));
     varSG2_s_rule2        = GetVarString(GETVARNAME(varSG2_s_rule2));
     varSG2_s_rule3        = GetVarString(GETVARNAME(varSG2_s_rule3));
     varSG2_s_rule4        = GetVarString(GETVARNAME(varSG2_s_rule4));
     varSG2_s_rule5        = GetVarString(GETVARNAME(varSG2_s_rule5));
     varSG2_s_rule6        = GetVarString(GETVARNAME(varSG2_s_rule6));
     varSG2_s_rule7        = GetVarString(GETVARNAME(varSG2_s_rule7));
     varSG2_s_rule8        = GetVarString(GETVARNAME(varSG2_s_rule8));

     varBAT_s_rule1        = GetVarString(GETVARNAME(varBAT_s_rule1));
     varBAT_s_rule2        = GetVarString(GETVARNAME(varBAT_s_rule2));
     varBAT_s_rule3        = GetVarString(GETVARNAME(varBAT_s_rule3));
     varBAT_s_rule4        = GetVarString(GETVARNAME(varBAT_s_rule4));
    

     varSG1_s_url          = GetVarString(GETVARNAME(varSG1_s_url), "192.168.2.108/fetch?imax=");
     varSG2_s_url          = GetVarString(GETVARNAME(varSG2_s_url), "192.168.2.108/fetch2?imax=");

     varSG1_s_sg1          = GetVarString(GETVARNAME(varSG1_s_sg1));
     varSG1_s_sg2          = GetVarString(GETVARNAME(varSG1_s_sg2));
     varSG1_s_sg3          = GetVarString(GETVARNAME(varSG1_s_sg3));
     varSG1_s_sg4          = GetVarString(GETVARNAME(varSG1_s_sg4));

     varSG2_s_sg1          = GetVarString(GETVARNAME(varSG2_s_sg1));
     varSG2_s_sg2          = GetVarString(GETVARNAME(varSG2_s_sg2));
     varSG2_s_sg3          = GetVarString(GETVARNAME(varSG2_s_sg3));
     varSG2_s_sg4          = GetVarString(GETVARNAME(varSG2_s_sg4));

#endif
#ifdef CALC_HOUR_ENERGYPRICE
     varCOST_f_fix       = GetVarFloat(GETVARNAME(varCOST_f_fix));

#endif

   }
};
VarStore varStore;



// SG-Ready --------------------------------------------------------------------------------
#ifdef SG_READY
// ------------------------------------------------------------------------------------------

/// @brief  nur definition, implementierung erfolgt weiter hinten
/// @param sgix 
/// @param mode 
/// @param var2 
/// @param hour 
void SetPVMeanOutput(uint8_t sgix, uint8_t mode , int var2, uint8_t hour);


/// @brief nur definition, implementierung erfolgt weiter hinten
/// @param sgix 
/// @param mode 
/// @param var2 
/// @param hour 
void setSGreadyOutput(uint8_t sgix, uint8_t mode, int var2, uint8_t hour);


/// -----------------------------------------------------------------------------------------
/// Class  SmartGridGS from Base Class SmartGrid
/// @brief SmartGrid with EPEX day-ahead price values ---------------------------------------
class SmartGridSG: public SmartGrid
{ 
  public:
  SmartGridSG(const char* epex) : SmartGrid(epex) {}

   /// @brief get AppRules from 'varSG_s_ruleX'
  /// @param sgix 
  /// @return 
  bool getAppRules(uint8_t sgix) 
  {
   
    if (this->bChangeFlag[sgix])
    {
      return false;
    }

    for (size_t i = 0; i < SG_HOURSIZE; i++)
    {
        setHour_iVar1(sgix, i,DEFAULT_SGREADY_MODE);
    }

    if (sgix == 0)
    {
     debug_println("*** getAppRules SG1");
     calcSmartGridfromConfig(sgix, varStore.varSG1_s_rule1.c_str());
     calcSmartGridfromConfig(sgix, varStore.varSG1_s_rule2.c_str());
     calcSmartGridfromConfig(sgix, varStore.varSG1_s_rule3.c_str());
     calcSmartGridfromConfig(sgix, varStore.varSG1_s_rule4.c_str());
     calcSmartGridfromConfig(sgix, varStore.varSG1_s_rule5.c_str());
     calcSmartGridfromConfig(sgix, varStore.varSG1_s_rule6.c_str()); 
     calcSmartGridfromConfig(sgix, varStore.varSG1_s_rule7.c_str());
     calcSmartGridfromConfig(sgix, varStore.varSG1_s_rule8.c_str()); 
    }
    else
    {
     debug_println("*** getAppRules SG2");
     calcSmartGridfromConfig(sgix, varStore.varSG2_s_rule1.c_str());
     calcSmartGridfromConfig(sgix, varStore.varSG2_s_rule2.c_str());
     calcSmartGridfromConfig(sgix, varStore.varSG2_s_rule3.c_str());
     calcSmartGridfromConfig(sgix, varStore.varSG2_s_rule4.c_str());
     calcSmartGridfromConfig(sgix, varStore.varSG2_s_rule5.c_str());
     calcSmartGridfromConfig(sgix, varStore.varSG2_s_rule6.c_str()); 
     calcSmartGridfromConfig(sgix, varStore.varSG2_s_rule7.c_str());
     calcSmartGridfromConfig(sgix, varStore.varSG2_s_rule8.c_str());
    }

    return true;
  }
  
  
  bool getAppRules() 
  {

    getAppRules(0);
    getAppRules(1);
   return true;
  }

  
  /// @brief set hour output for Application
  /// @param hour 
  void setAppOutputFromRules(uint8_t sgix, uint8_t hour) final
  {
    if ((bRule_OFF[0] == false) && (sgix == 0))
    {
      if (this->getHour_sgRule(0,hour) == SG_RULEMODE::SG_RULE_PV_PLUS)
      {
        //AsyncWebLog.printf("[SGready] SG01 PV_PLUS Mean:%dW hour:%d\r\n", this->getpvMean(), hour);
        SetPVMeanOutput(0,this->getHour_iVar1(0,hour), this->getHour_iVar2(0,hour), 24);
      }
      else
      {
        setSGreadyOutput(0,this->getHour_iVar1(0,hour), this->getHour_iVar2(0,hour), 24);
      }
    }
    else
    if ((bRule_OFF[1] == false) && (sgix == 1))
    {
      if (this->getHour_sgRule(1,hour) == SG_RULEMODE::SG_RULE_PV_PLUS)
      {
        //AsyncWebLog.printf("[SGready] SG02 PV_PLUS Mean:%dW hour:%d\r\n", this->getpvMean(), hour);
        SetPVMeanOutput(1,this->getHour_iVar1(1,hour), this->getHour_iVar2(1,hour), 24);
      }
      else
      {
        setSGreadyOutput(1,this->getHour_iVar1(1,hour), this->getHour_iVar2(1,hour), 24);
      }
      
    }
  }




  // https://www.e-netz-suedhessen.de/fileadmin/download/preisblatt_strom.pdf

  #define MWSTR 0.19
  /// @brief your individual calculation for Enduserprice in Euro-Cent (here: aWATTar DE)
  /// @param rawprice 
  /// @return 
  float calcUserkWhPrice(float rawprice)
  {
  // tadoPlus    = 1.785; // tado Aufschlag inc. MwSt
  // NetzEntgelt = 6.700; // Netzentgelt    inc. MwSt
  // Abgaben     = 7.516; // Umlagen, Abgaben, Steuern
  // ---> Summe  = 16.001cnt   dieser Wert ist in 'varCost_f_fix' definiert
  float fpriceUser = rawprice / 10.0;
  fpriceUser =  fpriceUser*1.19 + varStore.varCOST_f_fix;
  
    return fpriceUser;
  }

};

#define URL_EPEX_DATA "api.awattar.de"
SmartGridSG smartgridSG(URL_EPEX_DATA);


#ifdef CALC_HOUR_PV
// ************ PV Prediction with open-weather API
// https://api.open-meteo.com/v1/forecast?latitude=49.873&longitude=8.9605&hourly=global_tilted_irradiance_instant&models=icon_seamless&timezone=auto&tilt=9&azimuth=22&start_date=2026-05-29&end_date=2026-05-29
// Antwort:
// {"latitude":49.88,"longitude":8.959999,"generationtime_ms":0.0476837158203125,"utc_offset_seconds":7200,"timezone":"Europe/Berlin","timezone_abbreviation":"GMT+2","elevation":211.0,"hourly_units":{"time":"iso8601","global_tilted_irradiance_instant":"W/m²"},
// "hourly":{"time":["2025-07-28T00:00","2025-07-28T01:00","2025-07-28T02:00","2025-07-28T03:00","2025-07-28T04:00","2025-07-28T05:00","2025-07-28T06:00","2025-07-28T07:00","2025-07-28T08:00","2025-07-28T09:00","2025-07-28T10:00","2025-07-28T11:00","2025-07-28T12:00","2025-07-28T13:00","2025-07-28T14:00","2025-07-28T15:00","2025-07-28T16:00","2025-07-28T17:00","2025-07-28T18:00","2025-07-28T19:00","2025-07-28T20:00","2025-07-28T21:00","2025-07-28T22:00","2025-07-28T23:00"],
// "global_tilted_irradiance_instant":[0.0,0.0,0.0,0.0,0.0,0.0,0.1,33.7,95.8,157.3,280.1,419.9,471.6,336.0,201.4,387.1,383.9,333.8,200.6,176.2,48.2,3.7,0.0,0.0]}}

/* neue KI Umrechnung

// Gibt den UTC-Timestamp in Millisekunden für 00:00:00 Uhr Lokalzeit zurück
int64_t getMidnightTimestampMs() {
  struct tm timeinfo;
  
  // 1. Aktuelle Lokalzeit abrufen
  if (!getLocalTime(&timeinfo)) {
    Serial.println("Fehler: NTP-Zeit noch nicht synchronisiert");
    return 0;
  }

  // 2. Uhrzeit auf exakt Mitternacht (00:00:00) zurücksetzen
  timeinfo.tm_hour = 0;
  timeinfo.tm_min  = 0;
  timeinfo.tm_sec  = 0;
  
  // WICHTIG: -1 weist mktime() an, Sommer-/Winterzeit für diesen Tag neu zu prüfen
  timeinfo.tm_isdst = -1; 

  // 3. Zurück in UTC-Sekunden wandeln und mit 1000LL für Millisekunden multiplizieren
  time_t midnightUtcSec = mktime(&timeinfo);
  return (int64_t)midnightUtcSec * 1000LL;
}

void buildAwattarUrl() {
  int64_t startMs = getMidnightTimestampMs();
  
  if (startMs > 0) {
    // URL für die aWATTar API zusammensetzen (Beispiel für Deutschland)
    String url = "https://awattar.de" + String(startMs);
    
    Serial.println("API Request URL:");
    Serial.println(url);
  }
}
 
*/



/* KI umrechnung UTC

#include <time.h>
// 1. Zeitkonfiguration für Deutschland/Österreich (inkl. automatischer Sommerzeit)
const char* TZ_INFO = "CET-1CEST,M3.5.0,M10.5.0"; 

void setup() {
  Serial.begin(115200);
  
  // WLAN-Verbindung aufbauen (für NTP-Zeitsynchronisation notwendig)
  WiFi.begin("DEINE_WLAN_SSID", "DEIN_WLAN_PASSWORT");
  while (WiFi.status() != WL_CONNECTED) { delay(500); }

  // Interne Uhr des ESP32 per NTP synchronisieren
  configTzTime(TZ_INFO, "pool.ntp.org", "time.nist.gov");
  
  // Warten, bis die Zeit geladen wurde
  struct tm timeinfo;
  while (!getLocalTime(&timeinfo)) { delay(500); }
}

void loop() {
  struct tm timeinfo;
  if (getLocalTime(&timeinfo)) {
    // Aktuelle lokale Epochensekunden holen
    time_t jetzt_sekunden = mktime(&timeinfo);

    // Sekunden abziehen, die seit Mitternacht vergangen sind
    time_t mitternacht_sekunden = jetzt_sekunden - (timeinfo.tm_hour * 3600 + timeinfo.tm_min * 60 + timeinfo.tm_sec);

    // In aWATTar-Format konvertieren (Millisekunden auf UTC-Basis)
    // Da mktime() bereits die lokale Zeitzone einbezieht, müssen wir den UTC-Offset korrigieren
    // timeinfo.tm_gmtoff enthält auf dem ESP32 automatisch den aktuellen Offset in Sekunden (Winter +3600, Sommer +7200)
    time_t mitternacht_utc_sekunden = mitternacht_sekunden - timeinfo.tm_gmtoff;
    long long awattar_start_timestamp = (long long)mitternacht_utc_sekunden * 1000;

    // Ausgabe der API-Url für die Abfrage ab heute 0:00 Uhr
    Serial.print("HTTP-Abfrage-URL: ");
    Serial.print("https://awattar.de");
    // Hinweis: Für die serielle Ausgabe von long long wird ein Cast oder eine Hilfsfunktion benötigt
    Serial.println((unsigned long)(awattar_start_timestamp / 1000) * 1000); 
  }
  
  delay(60000); // Einmal pro Minute prüfen
}

// Mitternacht-Berechnung: Zieht die Stunden, Minuten und Sekunden der aktuellen lokalen Uhrzeit von den Gesamtekunden ab, 
// um exakt auf 00:00:00 Uhr lokaler Zeit zu springen.


*/

// !!! noch nicht getestet (KI-basierend) !!! by JG !!!
// Gibt den UTC-Timestamp in Millisekunden für 00:00:00 Uhr Lokalzeit zurück
int64_t getMidnightTimestampMs() 
{
  struct tm timeinfo;
  
  // 1. Aktuelle Lokalzeit abrufen
  if (!getLocalTime(&timeinfo)) {
    Serial.println("Fehler: NTP-Zeit noch nicht synchronisiert");
    return 0;
  }

  // 2. Uhrzeit auf exakt Mitternacht (00:00:00) zurücksetzen
  timeinfo.tm_hour = 0;
  timeinfo.tm_min  = 0;
  timeinfo.tm_sec  = 0;
  
  // WICHTIG: -1 weist mktime() an, Sommer-/Winterzeit für diesen Tag neu zu prüfen
  timeinfo.tm_isdst = -1; 

  // 3. Zurück in UTC-Sekunden wandeln und mit 1000LL für Millisekunden multiplizieren
  time_t midnightUtcSec = mktime(&timeinfo);
  return (int64_t)midnightUtcSec * 1000LL;
}



/// -----------------------------------------------------------------
/// @brief  SpartGridPV Class
/// -----------------------------------------------------------------
class SmartGridPV : public SmartGrid
{ 
   // friend class declaration
  friend class SmartGridSG;
  public:
   SmartGridPV(const char* sUrl) : SmartGrid(sUrl) {}

bool init()
{
  _isLoaded = true;
  //getAppRules(); // !!! todo Define getAppRules for SmartGridSG Class !!! by JG !!!
  _initUpdate = true;

  debug_println("[SG-PV]Init OK!");
  return true;
}


//WiFiClientSecure httpsclient; // 9.01.2025 jetzt hier local
//WiFiClientSecureCtx httpsclient;
/// ******* get PV prediction from open-meteo.com  ***********
/// @brief  open HTTP-Client GET data from "api.open-meteo.com"
bool downloadWebData(time_t* t_now, bool next)
{
#if defined ESP32 || defined ESP32-S2
  WiFiClientSecure httpsclient;
  httpsclient.setInsecure();
  httpsclient.setTimeout(HTTP_TIMEOUT); 
  httpsclient.setHandshakeTimeout(HTTP_TIMEOUT);
#else
  WiFiClientSecure httpsclient;
  httpsclient.setInsecure();
#endif

  String sRawResponse = " ";
  String sget = "";
  struct tm *now_tm = localtime(t_now);
  char output_day[11];
 
  if (next)
  {
    time_t nextday = *t_now + 86400;
    struct tm *nextday_tm = localtime(&nextday);
    strftime(output_day, sizeof(output_day), "%Y-%m-%d", nextday_tm);
    sDateNext = output_day;
    debug_printf("\r\n--> downloadWebData nexday: %s\r\n", sDateNext.c_str());
  }
  // today
  else
  {
     strftime(output_day, sizeof(output_day), "%Y-%m-%d", now_tm);
     sDateToday = output_day;
     debug_printf("\r\n--> downloadWebData today: %s\r\n", this->sDateToday.c_str());
  }

        sget = "GET /v1/forecast?hourly=global_tilted_irradiance_instant&models=icon_seamless&timezone=auto&"; 
       //sget += "latitude=49.873&longitude=8.961&tilt=9&azimuth=40";
         sget += varStore.varPV_s_urlapi; 
         sget += "&start_date=";
         sget += output_day;
         sget += "&end_date=";
         sget += output_day; 
         sget += " HTTP/1.1\r\nHost:api.open-meteo.com\r\n"; 
         //sget += "Connection:	keep-alive\r\n";
                
  debug_println(sget);

  debug_printf("\nStart connection to:  %s \r\n", _sHosturl.c_str());
  if (!httpsclient.connect(_sHosturl.c_str(), 443))
  {
    Serial.println("Connection failed!");
    return false;
  }
  else 
  {
    debug_print("try to connect ...");
    delay(200); // wichtig fuer ESP8255 ?
    debug_println("Connected!");
    
    httpsclient.println(sget);
    //httpsclient.println("Host:api.open-meteo.com\r\n");
    //httpsclient.println("Connection: close\r\n\r\n");

    while (httpsclient.connected())
    {
      debug_print('.');
      String line = httpsclient.readStringUntil('\n');
      if (line == "\r") {
        debug_println("headers received");
        break;
      }
    }
    sRawResponse = "";
    
    while (httpsclient.available()) 
    {
      char c = httpsclient.read();
      sRawResponse += c;
      debug_write(c);
    }
    httpsclient.printf("Connection: close\r\n\r\n");
    debug_println("connection: close");
    delay(200);

    //httpsclient.flush();
    int ix1         = sRawResponse.indexOf("\"hourly\"");
    int start_value = sRawResponse.indexOf("t\":[", ix1) + 4;
    int end_value   = sRawResponse.indexOf("]",start_value);

    // by JG:  Anpassung für 48h 
    if (next)
    {
       sHourValueNext = sRawResponse.substring(start_value, end_value);
    }
    else
    {
      sHourValueToday = sRawResponse.substring(start_value, end_value);
      sHourValueToday = sHourValueToday.substring(sHourValueToday.indexOf(',')+1);
      sHourValueToday += ",0.0";
       
      sHourValueNext = "";

      // new 5.6.2026
      char bufPVpredict[200];
      XPString xpPVpredict(bufPVpredict, sizeof(bufPVpredict));
      xpPVpredict = sHourValueToday.c_str();
      XParts parts= xpPVpredict.split(",");
      for (size_t i = 0; i < 24; i++)
      {
        float tempkw = round(atoi(parts.get_next()) * varStore.varPV_f_factor);
        this->setpvPredictkw(i, tempkw);
        //SmartGridSG::pvPredictkw[i] = tempkw;
        //smartgrid_hour[i].ivar_pvkw_predict = tempkw;
        debug_printf(" hour:%d, pvPredictkw:%d\r\n", i, this->getpvPredictkw(i));
      }
    }
 }
 return true;
}


/// @brief call in main loop 
/// @param time_now 
void loop(time_t* time_now)
{
   _looptime_now_tm = localtime(time_now);
   
    // get min for meantime
    if ((_loopminOld != _looptime_now_tm->tm_min))
    {
      _loopminOld = _looptime_now_tm->tm_min;
    }
    

    // get Date every hour + 1min
    if ((_loophourOld != _looptime_now_tm->tm_hour) && (_looptime_now_tm->tm_min ==1))
    {
      _loophourOld = _looptime_now_tm->tm_hour;
      _initUpdate = true;
    }
   

    if (_initUpdate)
    {
      _initUpdate = false;
      debug_println("[SG-PV] Read open-meteo PV Prediction");
      AsyncWebLog.println("[SG-PV] download open-meteo PV Prediction");
      if (!downloadWebData(time_now,false)) // false = akt. day
      {
        AsyncWebLog.println("[SG-PV] *ERROR*:download open-meteo PV Prediction");
      }
      delay(800);
    }
}

};
#define URL_OPEN_METEO "api.open-meteo.com" 
SmartGridPV smartgridPVPredict(URL_OPEN_METEO);
#endif
// --------------END CALC_HOUR_PV- SmartGridPV ----------------------------------------------




// ----------- main functions --------------------------------------------------------

/// @brief  REST message to a web-device instaed of switching a Relais-Output-Pin
/// @param s  REST url
/// @return 
bool sendSGreadyURL(String s)
{
  HTTPClient http;
  http.setConnectTimeout(HTTP_TIMEOUT); // 13.03.2025 fix: if url not found or down
  http.setTimeout(HTTP_TIMEOUT);        // 16.10.2025 global feste Zeit definiert

  if (s.startsWith("http:") == false)
  {
    debug_printf      ("[ERROR]: SGreadyURL not valid: '%s '\r\n",s.c_str());
    AsyncWebLog.printf("[ERROR]: SGreadyURL not valid: '%s '\r\n",s.c_str());
    return false;   
  }

  //AsyncWebLog.printf("[SGReady]sendSGreadURL:%s\r\n", s.c_str());
  int getlength;
  s.replace('#','%'); // because %xxx% is used as html insert marker
  http.begin(s);
  int httpResponseCode = http.GET();
  
  if (httpResponseCode > 0) 
  {
    getlength = http.getSize();
    if (getlength > 0)
    {
      debug_printf("send OK: SG ready url: %s\r\n", s.c_str());
      AsyncWebLog.printf("sendSGReadyURL OK: %s\r\n", s.c_str());
      http.end();
      return true;
    }
  }
  else 
  {
    AsyncWebLog.printf("[ERROR]: SG ready url: %s\r\n", s.c_str());
    debug_printf("httpResponseCode: %d\r\n", httpResponseCode);
  }
  // Free resources
  http.end();

  return false;
}


/// @brief Helper function for setSGreadyOutput
/// @param sgix 
/// @param mode 
/// @return 
String getValueFromSGMode(uint8_t sgix, uint8_t mode)
{
  String sRet="";

  if (sgix == 0)
  {
    switch (mode)
    {
     case 0:
     case 1:
       setcolor('b');
       sRet = varStore.varSG1_s_sg1;
      break;
     case 2:
      setcolor('g');
      sRet = varStore.varSG1_s_sg2;
      break;
     case 3:
      setcolor('y');
      sRet = varStore.varSG1_s_sg3;
      break;
     case 4:
      setcolor('r');
      sRet = varStore.varSG1_s_sg4;
      break;  
     default:
      break;
  }
 }
 else
 {
   switch (mode)
   {
    case 0:
    case 1:
       setcolor('b');
       sRet = varStore.varSG2_s_sg1;
      break;
    case 2:
      setcolor('g');
      sRet = varStore.varSG2_s_sg2;
      break;
    case 3:
      setcolor('y');
      sRet = varStore.varSG2_s_sg3;
      break;
    case 4:
      setcolor('r');
      sRet = varStore.varSG2_s_sg4;
      break;  
    default:
      break;
   }
 }
 return sRet;

}


/// @brief  Wallbox mit PVMean-Wert ansteuern
/// @param sgix 
/// @param mode 
/// @param var2 
/// @param hour 
void SetPVMeanOutput(uint8_t sgix, uint8_t mode , int var2, uint8_t hour)
{
  String sURL ="";
  String sVal="";

#ifdef WEB_APP
  AsyncWebLog.printf("[SGReady] SG0%d PVMean%d hour:%d var2:%d\r\n",sgix+1, smartgridSG.getpvMean(), hour, var2);   
#endif

  if (sgix == 0)
  {
    sURL = varStore.varSG1_s_url;
  }
  else
  {
    sURL = varStore.varSG2_s_url;
  }
  
  //PVMean
  int pmax = smartgridSG.getpvMean();
  if (pmax < 1000)
  { pmax = 0;}
  else
  if (pmax < 1100)
  {
    pmax = 1300;
  }

  sURL += "?pmax=" + String(pmax);


  AsyncWebLog.printf("[SGReady] SG0%d pmax URL:%s\r\n",sgix+1, sURL.c_str());   

  if (sURL.length() < 4)
  {
    debug_printf("[ERROR] URL not defined at: 'varSG%d_s_sg' \r\n",sgix+1);
    AsyncWebLog.printf("[ERROR] URL not defined at: 'varSG%d_s_url' \r\n",sgix+1);
    return;
  }
 
  sendSGreadyURL(sURL);

}


/// @brief  Main function (no class !!) output actual Values from Rules
/// @param mode SmartGrid-Mode
/// @param h    hour to set SmartGrid-Mode
void setSGreadyOutput(uint8_t sgix, uint8_t mode, int var2, uint8_t hour)
{
  if (hour > 23)
  { hour = ntpclient.getTimeInfo()->tm_hour;}
  debug_printf("*** SetSGready0%d Output: %d hour:%d\r\n",sgix+1, mode, hour);
#ifdef WEB_APP
  AsyncWebLog.printf("[SGReady] SG0%d set mode:%d hour:%d\r\n",sgix+1, mode, hour);   
#endif
  
  smartgridSG.setHour_iVar1(sgix,hour, mode); // override if value has changed
  smartgridSG.setHour_iVar2(sgix,hour,var2);
  //String sURL;
  //sURL.reserve(50);
  
  // activate switch only for actual hour
  if (hour != ntpclient.getTimeInfo()->tm_hour)
  {
    return;
  }
  
  String sURL ="";
  String sVal="";

  if (sgix == 0)
  {
    sURL = varStore.varSG1_s_url;
  }
  else
  {
    sURL = varStore.varSG2_s_url;
  }
  sURL += getValueFromSGMode(sgix, mode);
  AsyncWebLog.printf("[SGReady] SG0%d URL:%s\r\n",sgix+1, sURL.c_str());   


  if (sURL.length() < 4)
  {
    debug_printf("[ERROR] URL not defined at: 'varSG%d_s_sg' \r\n",sgix+1);
    AsyncWebLog.printf("[ERROR] URL not defined at: 'varSG%d_s_url' \r\n",sgix+1);
    return;
  }
 
  sendSGreadyURL(sURL);
  
}

/// @brief 
/// @param mode Mode 0=OFF 1=AUTO
/// @param h    hour to set SmartGrid-Mode
void setSGBattery(uint8_t mode, uint8_t hour)
{
  if (hour > 23)
  { hour = ntpclient.getTimeInfo()->tm_hour;}
  debug_printf("SetSGBattery: %d hour:%d\r\n",mode, hour);
#ifdef WEB_APP
  AsyncWebLog.printf("SGBattery: %d  hour:%d\r\n",mode, hour);   
#endif


  //smartgridPVPredict.setHour_iVar1(0,hour, mode); // override if value has changed


  //String sURL;
  //sURL.reserve(50);
  
  // activate switch only for actual hour
  if (hour != ntpclient.getTimeInfo()->tm_hour)
  {
    return;
  }
#ifdef MARSTEK_API
  switch (mode)
  {
  case 0:
  case 1:
    setcolor('b');
    marstek.setNextRequest(MarstekRequestType::ES_SETMODE_PASSIVE);  
    break;
  case 2:
    setcolor('g');
    marstek.setNextRequest(MarstekRequestType::ES_SETMODE_AUTO);
    break;
  
  default:
    break;
  }
#endif
}

#endif

// idee für Json client parser über http
// https://arduinojson.org/v6/example/http-client/
// für httpclient:
// https://arduinojson.org/v6/how-to/use-arduinojson-with-httpclient/


// --------------- get for getting data from fetch for Luxtronik and ABL-Wallbox ESP32 Apps -----------------
// ... until now no extra class definition...--> todo: define extra class
 enum { PAYLOADMAXSIZE = 100 };
    byte getHttpPayload[PAYLOADMAXSIZE] {0}; 
byte* httpGETRequest(const char* http_url) 
{
  HTTPClient http;
  WiFiClient _wificlient;
  int getlength = 0;
  //http.setTimeout(1000); // in msec
  //http.useHTTP10(true);
#ifdef ESP32
  http.setConnectTimeout(HTTP_TIMEOUT);
  http.setTimeout(HTTP_TIMEOUT);
#endif

  http.begin(_wificlient, http_url);

  // for TEST with autorisation!
  // _usern = "admin"; 
  // _passw = "xxxx-xxxx";
  //http.setAuthorization(_usern.c_str(), _passw.c_str());

  int httpResponseCode = http.GET();
  if (httpResponseCode > 0) 
  {
    
    getlength = http.getSize();
    if ((getlength > PAYLOADMAXSIZE) || (getlength <=0))
    {
      http.end();
      return NULL;
    }

    WiFiClient * w = http.getStreamPtr();
    w->readBytes(getHttpPayload, getlength);
    
    //debug_printf("payload length ?:%d Data: ", getlength);
    
    //for (size_t i = 0; i < 10; i++)
    // {
    //   debug_printf("%s",getHttpPayload[i]);
    // }
    // debug_println("...");
  }
  else 
  {
    debug_print(" httpGETRequest Error code: ");
    debug_println(httpResponseCode);
  }
  // Free resources
  http.end();
  if (getlength <= 0)
  {
    return NULL;
  }

  return getHttpPayload;
}


/// @brief Helper function for seperating csv
/// @param pSrc 
/// @param pMatch 
/// @return 
/*
String chomp(String& pSrc, char pMatch)
{
    int matchPos = pSrc.indexOf(pMatch);    // Find the first occurrence of the separator
    if (matchPos < 0)   // Separator was not found.
    {
        String ret = pSrc;  // Return the remainder of the source string.
        pSrc = "";          // Clear the source string
        return ret;
    }

    String ret = pSrc.substring(0, matchPos - 1);   // "Chomp" the start of the string up to the separator into the return value
    pSrc.remove(0, matchPos);                       // Remove everything up to and including the separator.
    return ret;
}
*/


String _powerWallbox  = "0.00";
String _powerWallbox2 = "0.00";
String _statusWallbox = "";
String _statusWallbox2= "";

void fetchCSV_Wallbox(const char* url)
{
  // 6,2.70,C2,5.00,5232889,01:51:12
  //    ^   ^--Status
  //    ^--- Power
  String sURL = "http://";
  sURL += url;
  const char * payload = (const char*)httpGETRequest(sURL.c_str());
  String  sPayload = payload;

  //AsyncWebLog.printf("[Wbox-Payload]<-:%s\r\n",sPayload.c_str());
  
  // test ? :
  //String s1 = chomp((String&)payload,',');
  //String s2 = chomp(sPayload,',');
  
  int pos1 = sPayload.indexOf(',');
  int pos2 = sPayload.indexOf(',',pos1+1);
  String sVal     = sPayload.substring(pos1+1, pos2);
  pos1 = sPayload.indexOf(',', pos2);
  pos2 = sPayload.indexOf(',', pos1+1);
  String sStatus  = sPayload.substring(pos1+1, pos2);
  if (sURL.indexOf("fetch2") > 0)
  {
    debug_printf      ("[WBox2]<-:%skW state:%s\r\n",sVal.c_str(), sStatus.c_str());
    AsyncWebLog.printf("[Wbox2]<-:%skW state:%s\r\n",sVal.c_str(), sStatus.c_str());
    _powerWallbox2 = sVal;
    _statusWallbox2 = sStatus;
  }
  else
  {
    debug_printf      ("[WBox1]<-:%skW state:%s\r\n",sVal.c_str(), sStatus.c_str());
    AsyncWebLog.printf("[Wbox1]<-:%skW state:%s\r\n",sVal.c_str(), sStatus.c_str());
    _powerWallbox = sVal;
    _statusWallbox = sStatus;
  }

  
}

String _powerHeatpump = "0";
void fetchCSV_Heatpump(const char* url)
{
  //          In      Out      U-L1
  // 808,0,0,3375440,106300,0,230839,3740,14190.48,12400.61
  //  ^--- Power
  String sURL = "http://";
  sURL += url;
  //sURL += "/fetchmeter";
  const char * payload = (const char*)httpGETRequest(sURL.c_str());
  String  sPayload = payload;
  int pos1 = 0;
  int pos2 = sPayload.indexOf(',');
  String sVal = sPayload.substring(pos1, pos2);
  debug_printf      ("[HPump]<-:%sW\r\n",sVal.c_str());
  AsyncWebLog.printf("[HPump]<-:%sW\r\n",sVal.c_str());
  _powerHeatpump = sVal;
}


#ifdef DISPLAY_OLED
/*
  U8glib Example Overview:
    Frame Buffer Examples: clearBuffer/sendBuffer. Fast, but may not work with all Arduino boards because of RAM consumption
    Page Buffer Examples: firstPage/nextPage. Less RAM usage, should work with all Arduino boards.
    U8x8 Text Only Example: No RAM usage, direct communication with display controller. No graphics, 8x8 Text only.

*/
// The complete list is available here: https://github.com/olikraus/u8g2/wiki/u8g2setupcpp
// Please update the pin numbers according to your setup. Use U8X8_PIN_NONE if the reset pin is not connected
#ifdef ESP32
#define SDA_PIN 5  
#define SCL_PIN 4
// Achtung --BÖSE FALLE -- verschieden Parameter-Reihenfolge bei HW_I2C und SW_I2C !!
U8G2_SSD1306_128X64_NONAME_F_HW_I2C u8g2(U8G2_R2,   U8X8_PIN_NONE,SCL_PIN,  SDA_PIN); 
//U8G2_SSD1306_128X64_NONAME_F_SW_I2C u8g2(U8G2_R0, SCL_PIN,      SDA_PIN,  U8X8_PIN_NONE);
#else
U8G2_SSD1306_128X32_UNIVISION_F_SW_I2C u8g2(U8G2_R0, /* clock=*/ 5, /* data=*/ 4, /* reset=*/ 16);
#endif


void drawDisplay_init(const char* ssid, const char* ip_adr)
{
  u8g2.begin();
  //u8g2.setDisplayRotation(U8G2_R2);
  //u8g2.clearBuffer();
  //u8g2.setFont(u8g2_font_logisoso16_tr);  // choose a suitable font
  u8g2.setFont(u8g2_font_8x13B_tr);  // choose a suitable font
  //u8g2.firstPage();
  //int i = 1;
  do
  {
    u8g2.drawStr(0,16,ssid);
    u8g2.drawStr(0,32, ip_adr);
  }while ( u8g2.nextPage() );
  delay(1000);
  u8g2.clearBuffer();
}


//uint16 page = 0;
void drawDisplay_loop()
{
   //if (page ==0)
    //{
     //page = 1;
     //u8g2.firstPage();
     //do
     //{
      // 1. Zeile
      //u8g2.setFont(u8g2_font_8x13_tr);
      u8g2.setCursor(0,10);
      u8g2.printf(ntpclient.getTimeString());
       //u8g2.printf("%4dW", marstek.getOnGridPower());

#if defined SML_TIBBER || defined SML_SERIAL || defined SML_ECOTRACKER
      // 2. Zeile 
      //u8g2.setFont(u8g2_font_8x13B_tr);
      u8g2.setCursor(0,27);
      u8g2.printf("%5d[W]", smldecoder.getWatt());
     //} while( u8g2.nextPage() );
     u8g2.sendBuffer();
     u8g2.clearBuffer();
    //}
}
#endif
#endif
// ----------- end OLED-Display--------------------------------------------------



void initFileVarStore()
{
  varStore.Load();
}       


/// @brief  Init WiFi
/// @return  false = AP-Mode, true= STA-Mode
bool initWiFi()
{
#ifdef MINI_32
   WRITE_PERI_REG(RTC_CNTL_BROWN_OUT_REG,0); // brownout problems
#endif
   WRITE_PERI_REG(RTC_CNTL_BROWN_OUT_REG, 0); //disable  brownout
   if (varStore.varWIFI_s_mode == "AP")
   {
    delay(100);
    Serial.println("INFO-WIFI:AP-Mode");
    WiFi.softAP(varStore.varDEVICE_s_name.c_str());   
    Serial.print("IP Address: ");
    SYS_IP = WiFi.softAPIP().toString();
    Serial.println(SYS_IP);
    return false;
   }
   else
   {
    debug_printf("INFO-WIFI:STA-Mode\r\n");
    WiFi.mode(WIFI_STA);
    WiFi.setHostname(varStore.varDEVICE_s_name.c_str());
    //WRITE_PERI_REG(RTC_CNTL_BROWN_OUT_REG, 0); //disable  brownout
    // Disable power saving to keep Wi-Fi active and ping response low
    //WiFi.setSleep(WIFI_PS_NONE);
    //WiFi.setTxPower(WIFI_POWER_21dBm);
    #if defined ESP32_S3_ZERO || defined MINI_32 || defined M5_COREINK
    WiFi.setTxPower(WIFI_POWER_5dBm);// brownout problems with some boards or low battery load for M5_COREINK
    //WiFi.setTxPower(WIFI_POWER_15dBm);// Test 15dB
    #endif
    #if defined DEBUG_PRINT && (defined ESP32_RELAY_X4 || defined ESP32_RELAY_X2)
    WiFi.setTxPower(WIFI_POWER_MINUS_1dBm); // decrease power over serial TTY-Adapter
    #endif
    WiFi.begin(varStore.varWIFI_s_ssid.c_str(), varStore.varWIFI_s_password.c_str());
   
    int i = 0;
    debug_printf("SSID:%s connecting\r\n", varStore.varWIFI_s_ssid.c_str());
    ///debug_printf("Passwort:%s\r\n", varStore.varWIFI_s_Password);
    while (!WiFi.isConnected())
    {
        debug_print(".");
        blinkLED();
        i++;  
        delay(100);
        if (i > 100)
        {
          ESP.restart();
        }
    }    
    SYS_IP = WiFi.localIP().toString();
    debug_println("CONNECTED!");
    #ifdef ESP32
    debug_printf("WiFi-Power:%d\r\n",WiFi.getTxPower())
    #endif
    debug_printf("WiFi-RSSI:%d\r\n",WiFi.RSSI());
    debug_print("IP Address: ");
    debug_println(SYS_IP);
    if (!ntpclient.begin(TimeZone, TimeServerLocal, TimeServer))
    {
     ESP.restart();
    }
   }
  return true;
}     

static uint reconectCount = 0;
static uint restartCount  = 0;
void testWiFiReconnect()
{
    if (varStore.varWIFI_s_mode == "STA")
    {
#ifndef ESP32
      debug_printf("[WiFi ] Mode:STA IP:%s RSSI:%d\r\n", WiFi.localIP().toString(), WiFi.RSSI());
      if  (WiFi.status() != WL_CONNECTED)
      {
        histRestartCount++;
        hist.putInt("restart",histRestartCount);

        //WiFi.reconnect();
        // Force reconnect without freezing the main loop execution
        WiFi.disconnect();
        WiFi.begin(varStore.varWIFI_s_ssid, varStore.varWIFI_s_password);
        setcolor('y');
        setLED(1);
      }
#endif

// V2.1 new: extra test with ping to GatewayIP       
#ifdef ESP32
      reconectCount++;
      if (reconectCount > 10) // Test nur jedes 10te mal bei --> 2sec + 30 --> 1x pro Minute 
      {
        reconectCount = 0;
        Ping.maxTime(); 
        if (Ping.ping(WiFi.gatewayIP(),5) > 0)
        {
         restartCount = 0;
         debug_printf("[PING ] response time : min:%d max:%d ms\n", Ping.minTime(), Ping.maxTime());
         AsyncWebLog.println("[PING] OK!");
        }
        else
        {
          
          restartCount++;
          WiFi.disconnect();
          delay(500); 
          WiFi.begin(varStore.varWIFI_s_ssid, varStore.varWIFI_s_password);
        }
      }

      if (restartCount > 5)
      {
        histRestartCount++;
        hist.putInt("restart",histRestartCount);
        ESP.restart();
      }
#endif     
    }   
    else
    {
      debug_printf("[WiFi ] Mode:AP IP:%s\r\n", WiFi.softAPIP().toString());
    }

    // Test if wifi is lost from router
}

#ifdef WEB_APP
// -------------------- WEBSERVER -------------------------------------------
// --------------------------------------------------------------------------

/// @brief replace placeholder "%<variable>%" in HTML-Code
/// @param var 
/// @return String
String setHtmlVar(const String& var)
{
  debug_print("func:setHtmlVar: ");
  debug_println(var);
  sFetch = "";
 
  if (var == "CONFIG") // read config.txt
  {
    return varStore.GetBuffer();;
  } 
  else
  if (var== "DEVICEID")
  {
    return varStore.varDEVICE_s_name;
  }
  else
  if (var == "INFO")
  {
     sFetch =    "Version    :";
     sFetch += SYS_Version;  
  #ifdef ESP32
     sFetch += "\nPlatform   :";
     sFetch +=  ESP.getChipModel();
  #else
     sFetch += "\nPlatform   :ESP8266";
  #endif
     sFetch += "\nBuild-Date :";
     sFetch +=  F(__DATE__);
     sFetch +=  ' ';
     sFetch  += F(__TIME__);
     sFetch += "\nIP-Addr    :";
     sFetch += SYS_IP;
     sFetch += "\nRSSI       :";
     sFetch += WiFi.RSSI();
     sFetch += "\nRestartCnt:";
     sFetch += histRestartCount;  
  #ifdef ESP32
     sFetch += "\nTemp.      :";
     sFetch += String(temperatureRead());   
     sFetch += "\nMinFreeHeap:";
     sFetch += String(ESP.getMinFreeHeap());
     sFetch += "\nFree Sketch:";
     sFetch += String(ESP.getFreeSketchSpace());
     sFetch += "\nAppFreq Mhz:";
     sFetch += String(getApbFrequency()/ 1000000); 
  #else
     sFetch += "\nFreeHeap   :";
     sFetch += String(ESP.getFreeHeap());
  #endif

#ifdef CALC_HOUR_PV
    sFetch += "\n\nPV-Mean15:";
    sFetch += String(smartgridSG.getpvMean());
 
    sFetch += "\r\nPV-Predict:\n";
    sFetch += smartgridPVPredict.getWebHourValueString(false);
#endif
#ifdef API_AWATTAR
     sFetch += "\r\nTado-Price:\n";
    for (size_t i = 0; i < 24; i++)
    {
      float f = float(smartgridSG.unsorted_userhour_price[i]) / 10.0;
      sFetch += f;
      if (i < 24-1)
      {
        sFetch += ',';
      }
    }
#endif
     return sFetch;
  }
  else
#ifdef CALC_HOUR_PV
  if (var == "KWH_HOUR_PV")
  {
     for (size_t i = 0; i < 24; i++)
     {
      sFetch += String(smartgridPVPredict.getkwh_pv_hour(i),2);
      if (i < 23)
      {
       sFetch += ", ";
      }
     }
     debug_println(sFetch);
     return sFetch;
  }
  else 
  if (var == "KWH_HOUR_NET_IN")
  {
     for (size_t i = 0; i < 24; i++)
     {
      sFetch += String(smartgridPVPredict.getkwh_netin_hour(i),2);
      if (i < 23)
      {
       sFetch += ", ";
      }
     }
     debug_println(sFetch);
     return sFetch;
  }
  else
  if (var == "PV_HOUR_PREDICT")
  {
     sFetch += smartgridPVPredict.getWebHourValueString(false);
     debug_println(sFetch);
     return sFetch;
  }
  else
  if (var == "PV_FACTOR") // factor Predict W/m2 to PV-Peak
  {
     return String(varStore.varPV_f_factor,5);
  }
  else
  if (var == "PV_MEAN")
  {
    return String(smartgridSG.getpvMean());
  }
#endif
#ifdef SG_READY
 if (var == "SGMODE")
  {
    //switch (SmartGridReadyStatus)
    switch (smartgridSG.getHour_iVar1(0,ntpclient.getTimeInfo()->tm_hour))
    {
    case 0:
    case 1:
      return "sg1";
      break;
    case 2:
      return "sg2";
      break;
    case 3:
      return "sg3";
      break;
    case 4:
      return "sg4";
      break;
    default:
      break;
    }
    return "";
  }
  if (var == "SGMODE2")
  {
    //switch (SmartGridReadyStatus)
    switch (smartgridSG.getHour_iVar1(1,ntpclient.getTimeInfo()->tm_hour))
    {
    case 0:
    case 1:
      return "sg1";
      break;
    case 2:
      return "sg2";
      break;
    case 3:
      return "sg3";
      break;
    case 4:
      return "sg4";
      break;
    default:
      break;
    }
    return "";
  }
  else

  if (var == "SGHOURMODE")
  {
    for (size_t i = 0; i < SG_HOURSIZE; i++)
    {
      sFetch += smartgridSG.getHour_iVar1(0,i); 
      if (i < SG_HOURSIZE-1)
      {
        sFetch += ',';
      }
    }
    //sFetch += '0';
    return sFetch;
  }
  else
  if (var == "SGHOURMODE2")
  {
    for (size_t i = 0; i < SG_HOURSIZE; i++)
    {
      //if (smartgridSG.getHour_sgRule(1,i) == SG_RULEMODE::SG_RULE_PV_PLUS)
      //{ 
      //  sFetch += 5;
      //}
      //else
      //{
       sFetch += smartgridSG.getHour_iVar1(1,i); 
      //}

      if (i < SG_HOURSIZE-1)
      {
        sFetch += ',';
      }
    }
    //sFetch += '0';
    return sFetch;
  }
  else

  if (var == "RULE_OFF")
  {
    if (smartgridSG.bRule_OFF[0])
    {
      return "OFF!";
    }
  }
  else
  if (var == "RULE_OFF2")
  {
    if (smartgridSG.bRule_OFF[1])
    {
      return "OFF!";
    }
  }
#endif
#ifdef MARSTEK_API
  else
  if (var == "MARSTEKMODE")
  {
    return marstek.getMode();
  }
#endif

#ifdef API_AWATTAR
 if (var == "DYNAMICPRICE")
 {
  for (size_t i = 0; i < 24; i++)
    {
      float f = float(smartgridSG.unsorted_userhour_price[i]) / 10.0;
      sFetch += f;
      if (i < 24-1)
      {
        sFetch += ',';
      }
    }
    return sFetch;
  }
#endif
  
 return "";

}

void notFound(AsyncWebServerRequest *request) 
{
    request->send(404, "text/plain", "Not found");
}

void initWebServer()
{ 
#ifdef ECOTRACK_SIMULATION
   //Route json request
  webserver.on("/v1/json",          HTTP_GET, [](AsyncWebServerRequest *request)
  {
    IPAddress ip = request->client()->remoteIP();
   
    if (ip.toString() == varStore.varMARSTEKAPI_s_url)
    {
      AsyncWebLog.printf("[MARST]<-ETRAC-getJson:\r\n");
    }
    String s = ecotrack.getJsonData_AllPhase();
    request->send(200, "application/json", s);
   
  });
 
    //Route json request FakeNOPV !!
  webserver.on("/fake/json",          HTTP_GET, [](AsyncWebServerRequest *request)
  {
    IPAddress ip = request->client()->remoteIP();
    AsyncWebLog.printf("[ECOT] GET-IP:%s\r\n", ip.toString().c_str());
    String s = ecotrack.getJsonData_FakeNoPV(1000);
    request->send(200, "application/json", s);
  });

#endif

  //Route for root / web page
  webserver.on("/",          HTTP_GET, [](AsyncWebServerRequest *request)
  {
    if (isSTA_MODE) 
    { 
      request->send(myFS, "/index.html", String(), false, setHtmlVar);
    }
    else
    { // "rescue page" for first run without valid Wifi-credentials or no valid data-system
      request->redirect("/ota_ap.html");
      //request->send(202, "text/plain", "goto: http://192.168.4.1/ota_ap.html");
    }
  });

  //Route for root /index web page
  webserver.on("/index.html",          HTTP_GET, [](AsyncWebServerRequest *request)
  {
   request->send(myFS, "/index.html", String(), false, setHtmlVar);
  });
 
  //Route for config web page
  webserver.on("/config.html",          HTTP_GET, [](AsyncWebServerRequest *request)
  {
   request->send(myFS, "/config.html", String(), false, setHtmlVar);
  });
  //Route for Info-page
  webserver.on("/info.html",          HTTP_GET, [](AsyncWebServerRequest *request)
  {
   String s = (String)
   varStore.SetVarString("varLogCount_s_val", ntpclient.getTimeString());
   request->send(myFS, "/info.html", String(), false, setHtmlVar);
  });

  //Route for gridhart
  webserver.on("/gridchart.html",          HTTP_GET, [](AsyncWebServerRequest *request)
  {
   request->send(myFS, "/gridchart.html", String(), false, setHtmlVar);
  });

  // Route for pvchart
  webserver.on("/pvchart.html",          HTTP_GET, [](AsyncWebServerRequest *request)
  {
   request->send(myFS, "/pvchart.html", String(), false, setHtmlVar);
  });
 

  // Route for meter
  webserver.on("/meter.html",          HTTP_GET, [](AsyncWebServerRequest *request)
  {
   request->send(myFS, "/meter.html", String(), false, setHtmlVar);
  });

  
  // Route for floorplan
  webserver.on("/floorplan.html",          HTTP_GET, [](AsyncWebServerRequest *request)
  {
   request->send(myFS, "/floorplan.html", String(), false);
  });

  // Route for floorplan icon
  webserver.on("/homefloor.png",      HTTP_GET, [](AsyncWebServerRequest *request)
  {
   request->send(myFS, "/homefloor.png", String(), false);
  });
  

  // chart Icon
  webserver.on("/chart.png",          HTTP_GET, [](AsyncWebServerRequest *request)
  {
   request->send(myFS, "/chart.png", String(), false);
  });

   // PV Icon
  webserver.on("/pvpanel.png",          HTTP_GET, [](AsyncWebServerRequest *request)
  {
   request->send(myFS, "/pvpanel.png", String(), false);
  });


  webserver.on("/sgready.html",          HTTP_GET, [](AsyncWebServerRequest *request)
  {
   request->send(myFS, "/sgready.html", String(), false, setHtmlVar);
  });

  webserver.on("/sgready2.html",          HTTP_GET, [](AsyncWebServerRequest *request)
  {
   request->send(myFS, "/sgready2.html", String(), false, setHtmlVar);
  });


  webserver.on("/sgbattery.html",          HTTP_GET, [](AsyncWebServerRequest *request)
  {
   request->send(myFS, "/sgbattery.html", String(), false, setHtmlVar);
  });

  
  webserver.on("/battery.html",          HTTP_GET, [](AsyncWebServerRequest *request)
  {
   request->send(myFS, "/battery.html", String(), false, setHtmlVar);
  });

  webserver.on("/dayaheadchart.html",          HTTP_GET, [](AsyncWebServerRequest *request)
  {
   request->send(myFS, "/dayaheadchart.html", String(), false, setHtmlVar);
  });

  webserver.on("/help.html",          HTTP_GET, [](AsyncWebServerRequest *request)
  {
   request->send(myFS, "/help.html", String(), false, setHtmlVar);
  });

 
  // homeauto.png
  webserver.on("/homeauto.png",          HTTP_GET, [](AsyncWebServerRequest *request)
  {
   request->send(myFS, "/homeauto.png", String(), false);
  });

   // heatpump.png
  webserver.on("/heatpump.png",          HTTP_GET, [](AsyncWebServerRequest *request)
  {
   request->send(myFS, "/heatpump.png", String(), false);
  });

  // sg
  webserver.on("/sg_dia.png",          HTTP_GET, [](AsyncWebServerRequest *request)
  {
   request->send(myFS, "/sg_dia.png", String(), false);
  });

  // reload  (sgready.html)
  webserver.on("/reload.png",          HTTP_GET, [](AsyncWebServerRequest *request)
  {
   request->send(myFS, "/reload.png", String(), false);
  });


  webserver.on("/meter.png",          HTTP_GET, [](AsyncWebServerRequest *request)
  {
   request->send(myFS, "/meter.png", String(), false);
  });


  webserver.on("/wallbox.png",          HTTP_GET, [](AsyncWebServerRequest *request)
  {
   request->send(myFS, "/wallbox.png", String(), false);
  });

  webserver.on("/battery.png",          HTTP_GET, [](AsyncWebServerRequest *request)
  {
   request->send(myFS, "/battery.png", String(), false);
  });

  webserver.on("/grid.png",          HTTP_GET, [](AsyncWebServerRequest *request)
  {
   request->send(myFS, "/grid.png", String(), false);
  });

  webserver.on("/floorplan.png",          HTTP_GET, [](AsyncWebServerRequest *request)
  {
   request->send(myFS, "/floorplan.png", String(), false);
  });

  webserver.on("/solarvorhersage.png",          HTTP_GET, [](AsyncWebServerRequest *request)
  {
   request->send(myFS, "/solarvorhersage.png", String(), false);
  });



   
  // index script jetzt extern !!
  webserver.on("/index.js",          HTTP_GET, [](AsyncWebServerRequest *request)
  {
   request->send(myFS, "/index.js", String(), false);
  });

  
  sFetch.reserve(200);
  webserver.on("/fetch", HTTP_GET, [](AsyncWebServerRequest *request)
  {
    if (request->args() > 0)
    {
    debug_println("GET-Argument: " + request->argName(0));
    debug_print("Value: ");
    //uint8_t i = 0;
    //String s  = request->arg(i);
    //debug_println(s);
    }
                                                                 // Index:
    sFetch = ntpclient.getTimeString();            // 0 = Time: 00:00
  #if (defined SML_TIBBER) || (defined SML_SERIAL) || (defined SML_TASMOTA) || (defined SML_ECOTRACKER)
    sFetch += ',';
    sFetch += smldecoder.getWatt();                // 1 = Grid Power [W]
    sFetch += ',';
    sFetch += smldecoder.getInputkWh();            // 2 = Grid Energy-In [kWh]
    sFetch += ',';
    sFetch += smldecoder.getOutputkWh();           // 3 = Grid Energy-Out[kWh]
  #endif
  #if defined EM1_UDP_SIMULATION || defined ECOTRACK_SIMULATION || defined SML_SERIAL || defined SML_ECOTRACKER
    sFetch += ',';
    sFetch += smldecoder.getRequestTimeout();     // 4 = Meter-Simulation timeout
  #else
    sFetch += ",0";
  #endif
  #ifdef MARSTEK_API
    sFetch += ',';
    sFetch += marstek.getSOC();                    // 5 = MARSTEK Bat SOC [%]
    sFetch += ',';
    sFetch += marstek.getOnGridPower();            // 6 = MARSTEK Bat Power +/- [W]
  #else
    sFetch += ",0,0";
  #endif
  #ifdef SUNGROW_MODBUS
    sFetch += ','; 
    sFetch += String(sungrowModbus.getPower_act1_w());    //   7 = PV-Power
    sFetch += ','; 
    sFetch += String(sungrowModbus.getEnergy_day_wh());    //  8 = PV Energy Day
    sFetch += ','; 
    sFetch += String(sungrowModbus.getEnergy_total_wh());  //  9 = PV Energy Total
  #else
    sFetch += ",1,1,1";
  #endif
    sFetch += ',';
    sFetch += _powerHeatpump;                          // 10= Heatpump

    sFetch += ',';
    sFetch += (int)(_powerWallbox.toFloat() * 1000);   // 11 = Wallbox
#if EXT_WALLBOX_COUNT == 2
    sFetch += ',';
    sFetch += (int)(_powerWallbox2.toFloat() * 1000);  // 12 = Wallbox2
    sFetch += ',';
    sFetch += _statusWallbox;                          // 13 = Status-Wallbox
    sFetch += ',';
    sFetch += _statusWallbox2;                         // 14 = Status-Wallbox
    sFetch += ',';
#endif    
    sFetch += smartgridSG.getkwh_netin_monthday_akt(); // 15 = Net-In Day
    sFetch += ',';
    sFetch += smartgridSG.getkwh_netout_monthday_akt();// 16 = Net-Out Day 
    sFetch += ',';
    sFetch += "end1,0,0,0,0,0,0,0,0,0,end2";     // for more values  
  
    request->send(200, "text/plain", sFetch);
    //debug_println("server.on /fetch: "+ s);
  });

  // ...a lot of code only for icons and favicons ;-))
  webserver.on("/manifest.json",          HTTP_GET, [](AsyncWebServerRequest *request)
  {
   request->send(myFS, "/manifest.json", String(), false);
  });
  webserver.on("/favicon.ico",          HTTP_GET, [](AsyncWebServerRequest *request)
  {
   request->send(myFS, "/favicon.ico", String(), false);
  });
  webserver.on("/apple-touch-icon.png",          HTTP_GET, [](AsyncWebServerRequest *request)
  {
   request->send(myFS, "/apple-touch-icon.png", String(), false);
  });
  webserver.on("/android-chrome-192x192.png",          HTTP_GET, [](AsyncWebServerRequest *request)
  {
   request->send(myFS, "/android-chrome-192x192.png", String(), false);
  });
  
  // extern Wetter für Raibach
  webserver.on("/regenradar.html",          HTTP_GET, [](AsyncWebServerRequest *request)
  {
   request->send(myFS, "/regenradar.html", String(), false);
  });
  

  // -------------------- POST --------------------------------------------------
  // config.html POST
  webserver.on("/config.html",          HTTP_POST, [](AsyncWebServerRequest *request)
  {
   //debug_println("Argument: " + request->argName(0));
   //debug_println("Value: ");
   uint8_t i = 0;
   String s  = request->arg(i);
   debug_println(request->arg(i));
   if (request->argName(0) == "saveconfig")
   {
       varStore.Save(s);
       //varStore.Load();
       // hier lösche ich den Restart-Count
       hist.putInt("restart",0);

   }
   //debug_println("Request /index3.html");
   request->send(myFS, "/config.html", String(), false, setHtmlVar);
  });

  
 // -------------------- POST --------------------------------------------------
 #ifdef SG_READY
 webserver.on("/sgready.html",          HTTP_POST, [](AsyncWebServerRequest *request)
 {
  uint8_t i = 0;
  int ihour  = request->arg(i).toInt();
  const String sArg = request->argName(0);
  debug_printf(      "sgready POST: arg: %s  value:%d\r\n",sArg.c_str(), ihour);
  AsyncWebLog.printf("sgready POST: arg: %s  value:%d\r\n",sArg.c_str(), ihour);

  //smartgridSG.bRule_OFF = true; // Test 22.07.2025 (do not change if manual set)

  if (sArg == "sg1")
  {
    smartgridSG.bChangeFlag[0] = true;
     setSGreadyOutput(0,1,0, ihour);
  }
  else
  if (sArg == "sg2")
  {
     smartgridSG.bChangeFlag[0] = true;
     setSGreadyOutput(0,2,0, ihour);
  }
  else
  if (sArg == "sg3")
  {
     smartgridSG.bChangeFlag[0] = true;
     setSGreadyOutput(0,3,0, ihour);
  }
  else
  if (sArg == "sg4")
  {
     smartgridSG.bChangeFlag[0] = true;
     setSGreadyOutput(0,4,0, ihour);
  }
  else
  if (sArg == "sg_off")
  {
    smartgridSG.bRule_OFF[0] = true;
  }
  else 
  if (sArg == "sgsreload")
  {
   smartgridSG.bChangeFlag[0] = false;
   smartgridSG.bRule_OFF[0]   = false;
   debug_println("sg01 sreload");
   smartgridSG.getAppRules(); 
   smartgridSG.setAppOutputFromRules(0,ntpclient.getTimeInfo()->tm_hour);

  }
  
  request->send(myFS, "/sgready.html", String(), false, setHtmlVar); 
 });

 
 
 webserver.on("/sgready2.html",          HTTP_POST, [](AsyncWebServerRequest *request)
 {
  uint8_t i = 0;
  int ihour  = request->arg(i).toInt();
  const String sArg = request->argName(0);
  debug_printf(      "sgready2 POST: arg: %s  value:%d\r\n",sArg.c_str(), ihour);
  AsyncWebLog.printf("sgready2 POST: arg: %s  value:%d\r\n",sArg.c_str(), ihour);

  //smartgridSG.bRule_OFF[x] = true; // Test 22.07.2025 (do not change if manual set)

  if (sArg == "sg1")
  {
    smartgridSG.bChangeFlag[1] = true;
     setSGreadyOutput(1,1,0, ihour);
  }
  else
  if (sArg == "sg2")
  {
     smartgridSG.bChangeFlag[1] = true;
     setSGreadyOutput(1,2,0, ihour);
  }
  else
  if (sArg == "sg3")
  {
     smartgridSG.bChangeFlag[1] = true;
     setSGreadyOutput(1,3,0, ihour);
  }
  else
  if (sArg == "sg4")
  {
     smartgridSG.bChangeFlag[1] = true;
     setSGreadyOutput(1,4,0, ihour);
  }
  else
  if (sArg == "sg_off")
  {
    smartgridSG.bRule_OFF[1] = true;
  }
  else 
  if (sArg == "sgsreload")
  {
   smartgridSG.bChangeFlag[1] = false;
   smartgridSG.bRule_OFF[1] = false;
   debug_println("sgsreload2");
   smartgridSG.getAppRules(); 
   smartgridSG.setAppOutputFromRules(1,ntpclient.getTimeInfo()->tm_hour);

  }
  
  request->send(myFS, "/sgready2.html", String(), false, setHtmlVar); 
 });



 /// new: set Battery
 webserver.on("/battery.html",          HTTP_POST, [](AsyncWebServerRequest *request)
 {
  uint8_t i = 0;
  int iVal  = request->arg(i).toInt();
  const String sArg = request->argName(0);
  debug_printf(      "sgready POST: arg: %s  value:%d\r\n",sArg.c_str(), iVal);
  AsyncWebLog.printf("sgready POST: arg: %s  value:%d\r\n",sArg.c_str(), iVal);

  //smartgridSG.bRule_OFF = true; // Test 22.07.2025 (do not change if manual set)

  if (sArg == "sg1")
  {
    AsyncWebLog.print("BAT Passive\r\n");
    setSGBattery(1, iVal); 
  }
  else
  if (sArg == "sg2")
  {
     AsyncWebLog.print("BAT Auto\r\n");
     setSGBattery(2, iVal);
  }
  else
  if (sArg == "sg_off")
  {
     AsyncWebLog.print("todo: BAT no_rules\r\n");
    //smartgridSG.bRule_OFF[0] = true;
  }
  else 
  if (sArg == "sgsreload")
  {
   AsyncWebLog.print("todo: BAT reload\r\n");
   //smartgridSG.bRule_OFF[0] = false;
   //debug_println("sgsreload");
   //smartgridSG.getAppRules(); 
   //smartgridSG.setAppOutputFromRules(ntpclient.getTimeInfo()->tm_hour);
  }
  request->send(myFS, "/battery.html", String(), false, setHtmlVar); 
 });
 #endif 
 
  
   // init Webserver for libs
  AsyncWebLog.begin(&webserver);
  AsyncWebOTA.begin(&webserver);
  AsyncWebApp.begin(&webserver);

  webserver.onNotFound(notFound);
  webserver.begin();
}
#endif


////////////////////////////////////////////////////
/// @brief setup
////////////////////////////////////////////////////
void setup() 
{
  Serial.begin(115200); 
  delay(500);                                    
  initLED();
  Serial.println("***START***");    
  //Serial.printf("PSRAM Total heap %d, PSRAM Free Heap %d\n",ESP.getPsramSize(),ESP.getFreePsram()); 
  delay(1000);
  initSPIFFS();
  initFileVarStore(); 
  initHistory();
  setcolor('b'); // blue

  isSTA_MODE = initWiFi();
  initWebServer(); 

  #ifdef DISPLAY_OLED
    drawDisplay_init(varStore.varWIFI_s_ssid.c_str(), SYS_IP.c_str());
#endif

  setcolor('g'); // green
  setLED(1);
  delay(1000);
  if (!isSTA_MODE)
  {
    return;
  }

#if (defined SML_SERIAL)
  smldecoder.init(SML_RX_GPIO);
#endif
#if defined SML_TIBBER || defined SML_TASMOTA || defined SML_ECOTRACKER
  smldecoder.init(varStore.varSML_s_url.c_str(), varStore.varSML_s_user.c_str(), varStore.varSML_s_password.c_str());
#endif

#if (defined EM1_UDP_SIMULATION) 
   shellyEMx.init(varStore.varEMX_i_port, varStore.varEMX_f_filterfactor, varStore.varEMX_i_pollsec);
#endif
#ifdef MARSTEK_API
   marstek.init(varStore.varMARSTEKAPI_s_url, varStore.varMARSTEKAPI_i_port,varStore.varMARSTEKAPI_i_pollsec);
#endif
#ifdef ECOTRACK_SIMULATION 
#ifdef ECOTRACK_MDNS_ON
   const char* mdnsBaseName = ECOTRACK_MDNS_BASENAME;
   ecotrack.begin(varStore.varEMX_f_filterfactor,true,mdnsBaseName);
#else
   ecotrack.begin(1,false,"-");
#endif
#endif

#ifdef SUNGROW_MODBUS
  sungrowModbus.init(varStore.varSungrow_s_url.c_str()); 
#endif

#ifdef CALC_HOUR_PV
  smartgridPVPredict.init();
#endif

#ifdef SG_READY
 smartgridSG.init();
#endif

AsyncWebLog.printf("****** INIT END ***** %s\r\n", ntpclient.getTimeString());
}


const unsigned long   TimerFastDuration   = 900;
unsigned long   TimerFast = 0;
const unsigned long   TimerSlowDuration   = 2011;   
unsigned long   TimerSlow = 0;
////////////////////////////////////////////////
/// @brief loop
////////////////////////////////////////////////
void loop() 
{
   unsigned long currentMillis = millis();
   // --- TimerSlowDuration --------------------------------------------
   if ((currentMillis - TimerSlowDuration) > TimerSlow) 
   {
    TimerSlow = currentMillis;                      // Reset time for next event
    testWiFiReconnect();
    ntpclient.update();  
    time_t tt = ntpclient.getUnixTime(); 
    //AsyncWebLog.printf("[NTP] %s\r\n", ntpclient.getTimeString());
    //debug_printf("[NTP] %s\r\n", ntpclient.getTimeString())

#ifdef DISPLAY_OLED
    drawDisplay_loop();
#endif
    
   if(!isSTA_MODE)
   {
    delay(1);
    return;
   }
    
   
#ifdef SUNGROW_MODBUS
   sungrowModbus.poll();
#endif
#ifdef CALC_HOUR_PV
   smartgridPVPredict.calcHourkWh(&tt, smldecoder.getInputkWh(), smldecoder.getOutputkWh()*1000);
 #ifdef SUNGROW_MODBUS
   smartgridPVPredict.calcHourPV(&tt,sungrowModbus.getPower_act1_w(), sungrowModbus.getEnergy_day_wh(), smldecoder.getOutputkWh()*1000);
 #endif
   smartgridPVPredict.loop(&tt);
#endif

#ifdef SG_READY
   smartgridSG.loop(&tt);
#endif


// until now hardcoded
#ifdef EXT_POWER_DATA
   fetchCSV_Heatpump(EXT_LUX_URL);
   fetchCSV_Wallbox(EXT_WB1_URL);
  #if EXT_WALLBOX_COUNT == 2
   fetchCSV_Wallbox(EXT_WB2_URL);
  #endif
#endif

#ifdef SML_ECOTRACKER
   smldecoder.read();  // slow update for reading from external EM1 Simulation
#endif

#if (defined EM1_UDP_SIMULATION) 
    if (shellyEMx.getRequestTimeout()) 
    {
      setcolor('r');
      setLED(1);
    }

    if(smldecoder.getRequestTimeout())
    {
      setcolor('r');
      setLED(1);
    }
    else
#endif
    {
      setcolor('g');
    }
  //AsyncWebLog.printf("[R-OFF]:SG1:%d SG2:%d %s\r\n", smartgridSG.bRule_OFF[0], smartgridSG.bRule_OFF[1], ntpclient.getTimeString());
  AsyncWebLog.printf("[SML  ]P:%d In:%.1f Out:%.1f\r\n", smldecoder.getWatt(), smldecoder.getInputkWh(), smldecoder.getOutputkWh());
  }// ----end TimerSlowDuration ---------------------------------------------


  // --- TimerFastDuration --------------------------------------------------
  if (currentMillis - TimerFastDuration > TimerFast)
  {
    TimerFast = currentMillis;
#if defined SML_TASMOTA || defined SML_TIBBER || defined SML_SERIAL
    smldecoder.read();
#endif 

#if (defined EM1_UDP_SIMULATION) 
    shellyEMx.setData_AllPhase(smldecoder.getWatt(),smldecoder.getInputkWh(),smldecoder.getOutputkWh());
#endif
#ifdef ECOTRACK_SIMULATION
    ecotrack.setData_AllPhase(smldecoder.getWatt(),smldecoder.getInputkWh(),smldecoder.getOutputkWh());
#endif

  blinkLED();
  } //  ----- end TimerFastDuration --------------------------------------------

 #if (defined EM1_UDP_SIMULATION) || (defined EM3_UDP_SIMULATION)
    shellyEMx.loop();
 #endif
#ifdef MARSTEK_API 
    marstek.loop(); 
#endif
}


