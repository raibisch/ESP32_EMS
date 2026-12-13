#ifndef SMART_GRID_H
#define SMART_GRID_H

#include <Arduino.h>

          
#ifdef ESP32
#ifdef ESP32_C3
  #include <HTTPClient.h>
  #include <AsyncTCP.h>
  #include <ESPmDNS.h>
  #include <WiFi.h>
  #include <HTTPClient.h> 
  #include <Preferences.h>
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
  #include <WiFiClientSecure.h>          // Build-in !
  #include <HTTPClient.h> 
  #include <Preferences.h>
#endif
#else
  #include <ESP8266WiFi.h>
  #include <ESP8266HTTPClient.h>
#endif

  #include <ArduinoJson.h>

#include "fs_switch.h"

#include "ESP32ntp.h"
#include "XPString.h"
#include "AsyncWebLog.h"

//#define DEBUG_ACTUAL_LIB

// Wandelt Source-Code Variablen-Nam varVALUE_i_ABL_minAmpere en in String um :-))
#define GETVARNAME(Variable) (#Variable)

  // 12.10.2025 change to awattar api with hour data because of weak connection to energy-charts and change to 15min data
  //https://api.awattar.de/v1/marketdata
  #define API_AWATTAR
 
 //#define SG_1DAYHOUR_SIZE 24
 #define SG_2DAYHOUR_SIZE 48
 #define SG_HOURSIZE SG_2DAYHOUR_SIZE

/* todo include in Class 
.. maybe with compiler switch
void initHistory()
{
   hist.begin("history", false); // use history
   ABL_Wh_Sum_old = hist.getULong64("whsum",0);
   ABL_Wh_Sum_akt = ABL_Wh_Sum_old;
   debug_printf("restored ABL_Wh_Sum_old= %d\r\n",ABL_Wh_Sum_old);
   SYS_RestartCount = hist.getInt("restart",0);
   SYS_TimeoutCount = hist.getInt("timeout",0);
   SYS_ChargeCount =  hist.getInt("charge",0);
   debug_printf("restored = %d\r\n",SYS_RestartCount);
}
*/
   
   #define DEFAULT_SGREADY_MODE 2
   #define DEFAULT_WALLBOX_WATT 1400
   

   enum SG_RULEMODE
   {
    SG_RULE_FIX = 1,         // fixe Vorgabe
    SG_RULE_EPEX_LOWHOUR,    // Strompreis Niedrig-Zeiten  
    SG_RULE_EPEX_HIGHHOUR,   // Strompreis Hoch-Zeiten 
    SG_RULE_EPEX_LOWLIMIT,   // Strompreis unteres Limit 
    SG_RULE_EPEX_HIGHLIMIT,  // Strompreis oberes Limit
    SG_RULE_PV_PREDICT,      // PV-Vorhersage als Vorgabe
    SG_RULE_PV_PLUS,         // todo: PV-Mitterwert als Vorgabe
    SG_RULE_NET_ZERO,         // todo: Nulleinspeisung als Vorgabe
    SG_RULE_BAT_OFFSET,      // todo: Offset to Grid-Power to BATT
    SG_RULE_BAT_MIN_KW,      // todo:  minimum grid-out for battery start
    SG_RULE_BAT_SET,         // todo: Set Battery OFF=0  Auto=1

    SG_RULE_OFF,           //  do not switch every hour
    SG_RULE_UNVALID = 0xFF
   };



   struct SG_HOUR_DATA
   {
    int ivar_dayahead = 0;  // Mittelwert aus 15min Day-Ahead-Werten oder direkt von awattar als Stundenwert
    int ivar1 = DEFAULT_SGREADY_MODE; // SG-ready-mode
    int ivar2 = DEFAULT_WALLBOX_WATT;
    int ivar_setpoint = 10;
    int ivar_batmode = 1;
    SG_RULEMODE sgRule = SG_RULEMODE::SG_RULE_FIX;
   };

  struct SG_HISTORY_PRICE_DATA
  {
    float sum = 0;
    float month [12] {0};   // Month-index 0..11
    float monthday[32] {0}; // Day-index   1..31 
    float hour[24] {0};     // Hour-index  0..23
  };

  struct SG_HISTORY_WH_DATA
  {
    
    uint32_t sum = 0;
    uint32_t hour[24] {0};     // Hour-index  0..23
    uint32_t monthday[32] {0}; // Day-index   1..31 !! 0 is unused !!
    uint32_t month [12] {0};   // Month-index 0..11
  };


  // 15 x 1 Minute = 15min
  #define PVPREDICT_MEAN_ARRAY_SIZE 15
  struct PVpredict
  {
    uint hourkW[24];
    uint wattMeanArray[PVPREDICT_MEAN_ARRAY_SIZE] {0};
    uint wattMean = 0;  // 15min Mittelwert
    uint32_t wattMeanSum = 0;
    uint16_t MeanCount = 0;
    uint16_t MeanHead  = 0;
  };


class SmartGrid
{
  public: 
   bool bRule_OFF[2] {false};
   bool bChangeFlag[2] {false};
 
  private:
   SmartGrid(); // private constructor

  #ifdef CALC_HOUR_ENERGYPRICE
    // price in cent... spaeter als funktion
    float akt_flexprice = 0;
    float akt_fixprice  = 0;
    //float flexprice_sum = 0;
    //float flexprice_day =0;
    float flexprice_month [12] {0};
    float flexprice_monthday[32] {0};
    float flexprice_hour[24] {0};
   
    //float fixprice_sum = 0;
    //float fixprice_day = 0;
    float fixprice_month[12] {0};
    float fixprice_monthday[32] {0};
    float fixprice_hour[24] {0};
#endif

  // ... sollte ersetzt werden durch:
  // fixprice wird dann aus den Wh-Werten mit fixprice berechnet !!
  // Vorteil: der fixprice kann nachträglich noch verändert werden !!
  // Achtung bisher nicht benutzt !!!
  SG_HISTORY_PRICE_DATA sg_flexprice_history;
  SG_HISTORY_WH_DATA    sg_wh_netin_history;
  SG_HISTORY_WH_DATA    sg_wh_netout_history;
#ifdef CALC_HOUR_PV
    SG_HISTORY_WH_DATA  sg_wh_pv_history;
#endif
  
  protected:
    bool _initUpdate = true;
    uint16_t _loophourOld = 99;
    uint16_t _loopminOld  = 99;
    String sHourValueToday  = "";
    String sHourValueNext   = "";
    String sDateToday   = "00-00-0000";
    String sDateNext    = "00-00-0000";
    String _sHosturl= "";
    bool _isLoaded = false;
    struct tm *_looptime_now_tm = NULL;
       
    void GetSortedIndices(int16_t numbers[], int16_t indices[], uint16_t size);
    void GetSortedIndices2(int16_t numbers[], int16_t indices[], uint16_t begin, uint16_t end);

   // https-client (for EPEX API call)
   //Preferences nvsData;  //  by JG: new not testet  

   virtual float calcUserkWhPrice(float rawprice) {  /* define what to do*/ return 0;}; // override 
   virtual void  setAppOutputFromRules(uint8_t sgix, uint8_t hour){ /* define what do do*/};           // override

  public:
     SmartGrid(const char sURL[]);
    ~SmartGrid ();

    int  getpvPredictkw(int hour); 
    void setpvPredictkw(int hour, int value); 
    
    int  getpvMean();
    void updatepvMean(int value);
  
    // virtual functions
    virtual bool init();
    virtual bool downloadWebData(time_t* time_now, bool next);
    virtual bool getAppRules(){return false;};    // override !  
    virtual void loop(time_t* time_now);
    virtual float getUserkWhFixPrice() {return 30.0;}; // override !

    void calcHourPrice(time_t* time_now, float akt_kwh);
    void calcHourkWh(time_t* time, float akt_kwhInNet, float kwhOutNet); // NEW 28.11.2025 NEU: 02.11.2026 Erweiturung auf kwhOutNet
   
    bool calcSmartGridfromConfig(uint8_t ix, const char* psSGRule);
     
    //void setSmartGridRules();
    bool setHour_iVar1(uint8_t sgix, uint8_t hour, int var1);
    int  getHour_iVar1(uint8_t sgix, uint8_t hour);
    bool setHour_iVar2(uint8_t sgix, uint8_t hour, int var2);
    int  getHour_iVar2(uint8_t sgix, uint8_t hour);
  
    // new: for PVMean
    SG_RULEMODE getHour_sgRule(uint8_t sgix, uint8_t hour) { if (hour >= SG_HOURSIZE)
                                                            {return SG_RULEMODE::SG_RULE_UNVALID;}
                                                            return smartgrid_hour_array[sgix][hour].sgRule; 
                                                           };


    //void refreshWebData(bool b=true) { _initUpdate = b;};
    String getWebHourValueString(bool next);
    float getUserkWhPrice(uint8_t hour);
    String getWebDate(bool next);
  
    //String getPVData(tm time);

    // todo 4.10.2025 15min DayAhead
    String calc1hMiddlefrom15mDayAhead(const char* ps15minDayAhead);

    //SG_HOUR_DATA smartgrid_hour[SG_HOURSIZE];

    #define SG_HOUR_ARRAY_SIZE 2
    SG_HOUR_DATA smartgrid_hour_array[SG_HOUR_ARRAY_SIZE][SG_HOURSIZE];
   
    int16_t unsorted_userhour_price[SG_HOURSIZE];
    int16_t sorted_epexhour_price[SG_HOURSIZE];

    // jetzt alles noch public ...
    float hour_kwhIn_start = 0;
    float hour_kwhOut_start = 0;
#ifdef CALC_HOUR_PV
    uint32_t hour_pv_wh_start = 0;
    uint32_t hour_netout_wh_start = 0;
#endif 

#ifdef CALC_HOUR_PV
    void calcHourPV(time_t* time_now,uint32_t akt_watt, uint32_t akt_wh_pv, uint32_t akt_wh_NetOut);
#endif 
   
  #ifdef CALC_HOUR_ENERGYPRICE
    //float getAktFixprice() {return akt_fixprice;};
    //float getAktFlexprice() {return akt_flexprice;};

    float getFlexprice_hour(uint8_t hour);
    float getFlexprice_monthday(uint8_t monthday);
    float getFlexprice_month(uint8_t month);

    float getFixprice_hour(uint8_t hour);
    float getFixprice_monthday(uint8_t monthday);
    float getFixprice_month(uint8_t month);

    bool saveCost(const char* filename, String & data);
    bool copyCost(const char* filenameSource, const char* filenameDest);

    bool loadCost_monthday();
    bool updateCost_monthday(uint8_t monthday);
  
    bool loadCost_month();
    bool updateCost_month(uint8_t month);
  #endif 
    float getkwh_netin_hour(uint8_t h);
    float getkwh_netin_monthday(uint8_t h);
    float getkwh_netin_monthday_akt();

    float getkwh_netout_hour(uint8_t h);
    float getkwh_netout_monthday(uint8_t);
    float getkwh_netout_monthday_akt();
    
  #ifdef CALC_HOUR_PV
   float getkwh_pv_hour(uint8_t hour);
  
  #endif
};

#endif
