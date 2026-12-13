#include "SmartGrid.h"

//#undef DEBUG_PRINT

#if defined DEBUG_PRINT 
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


static PVpredict pvpredict;

//----------------------------------------------------public Functions----------------------------------------------------

//default constructor 
SmartGrid::SmartGrid(){} // private constructor

SmartGrid::SmartGrid(const char* url)
{
  bRule_OFF[0] = false;
  bRule_OFF[1] = false;
  bChangeFlag[0] = false;
  bChangeFlag[1] = false;

  _sHosturl.reserve(40);
  _sHosturl= url;

  debug_printf("DayAhead-URL: %s\r\n", _sHosturl);
}

/*-----------------------------
destructor for class, not needed by Arduino but for complete class. Calls Arduino end function
*/
SmartGrid::~SmartGrid(){}

bool SmartGrid::init()
{
#ifdef CALC_HOUR_ENERGYPRICE
  loadCost_monthday();
  loadCost_month();
#endif 
  
  _isLoaded = true;
  getAppRules();
  _initUpdate = true;

  debug_println("SmartGrid-Init OK!");
  return true;
}

/// @brief so geht es jetzt !!! (Zugriff auf in SmartGrid definierte Variable in abgeleiteter Klasse)
/// @param hour 
/// @return 
int SmartGrid::getpvPredictkw(int hour) { return pvpredict.hourkW[hour];}; 

/// @brief so get es jetzt !!!
/// @param hour 
/// @param value 
void SmartGrid::setpvPredictkw(int hour, int value) { pvpredict.hourkW[hour] = value; }; 
  

/// @brief  Mittelwert PV-Leistung
/// @return 
int SmartGrid::getpvMean() { return pvpredict.wattMean;}

/// @brief Berechne Mittelwert PV-Leistung
/// @param value 
void SmartGrid::updatepvMean(int newValue)
{

 if (pvpredict.MeanCount == PVPREDICT_MEAN_ARRAY_SIZE)
 {
  pvpredict.wattMeanSum -= pvpredict.wattMeanArray[pvpredict.MeanHead];
 }
 else
 {
   pvpredict.MeanCount++;
 }
 
 // Neuen Wert speichern und aufsummieren
 pvpredict.wattMeanArray[pvpredict.MeanHead] = newValue;
 pvpredict.wattMeanSum += newValue;

 // Index kreisförmig weiterschalten
 pvpredict.MeanHead = (pvpredict.MeanHead + 1) % PVPREDICT_MEAN_ARRAY_SIZE;
 pvpredict.wattMean = pvpredict.wattMeanSum / pvpredict.MeanCount; 
  
/*
  // Funktion zur Berechnung des gleitenden Mittelwerts (Fenstergröße: 10)
    const size_t WindowSize = 10; // Hier die gewünschte Filtergröße eintragen 
    static int buffer[WindowSize] = {0};
    static size_t head = 0;
    static size_t count = 0;
    static long sum = 0; // 'long' verhindert Überläufe bei der Addition

float filterRawValue(int newValue) {
   
   
    if (count == WindowSize) {
        // Buffer voll: Ältesten Wert von der Summe abziehen
        sum -= buffer[head];
    } else {
        count++;
    }

    // Neuen Wert speichern und aufsummieren
    buffer[head] = newValue;
    sum += newValue;

    // Index kreisförmig weiterschalten
    head = (head + 1) % WindowSize;

    // Mittelwert zurückgeben
    return (float)sum / count;
}
*/

  
}




/// @brief 1h Mittelwert aus 15min DayAhead Werten berechnen und in String ablegen
/// @param ps15minDayAhead 
/// @return 1h Mittelwerte (0h..23h)

/* wird mit awattar api nicht gebraucht :-))
============================================
String SmartGrid::calc1hMiddlefrom15mDayAhead(const char* ps15minDayAhead)
{
  
  String sDayAhead1h = "";
  sDayAhead1h.reserve(400);
  char buf1[800]; 
  char buf2[20];
  XPString sgString(buf1, 800);
  XPString sg1h(buf2, 20);

  uint16_t hour = 0;
  float price   = 0;


  //debug_println("\r\n*** calc1hMiddle_1: ")
  //debug_println(ps15minDayAhead);

  sgString.copy(ps15minDayAhead);
  debug_println("*** calc1hMiddle_2: ")
  debug_println(sgString);
  

  XParts parts= sgString.split(",");

  
  
  for (size_t i = 0; i < 96; i++)
  {
    if (!parts.has_next())
    {return "0";}

    price = price + atof(parts.get_next());
    debug_printf("i=%d hour=%d price= %1.4f\r\n",i,hour,price);
    if ((i % 4) == 0) 
    {
      hour = hour + 4;
      price = price / 4.0;

      sg1h.format_P("%f", price);
      sDayAhead1h += sg1h;
      if (i < 98)
      {sDayAhead1h += ',';}
      price = 0;
    }
  }
  
  
  debug_printf("sDayAhead1h:%s\r\n", sDayAhead1h.c_str());
  
  return sDayAhead1h;
}
*/


/// @brief parse Rule-String from config.txt
/// @param ix    SG0 or SG1
/// @param psSGRule Rule-String
/// @return 
bool SmartGrid::calcSmartGridfromConfig(uint8_t sgix, const char* psSGRule)
{
   char buf1[30]; 
   XPString sgString(buf1, 30);
   char buf2[20];
   XPString sgRuleMode(buf2,20);

   sgString = psSGRule;
   uint8_t hour1; 
   uint8_t hour2;
   uint    var1, var2;
   SG_RULEMODE rule;

  

   debug_print("*** calcSmartGridFromConfig: ");
  

   if (sgix > 1)
   {
    debug_printf("\r\n *** ERROR: SG > 1 out of range\r\n");
    return false;
    } 

   if (sgString.length() < 10)
   {
    debug_printf("\r\n sgRuleMode-String not defined\r\n");
    return false;
   }
   debug_printf(" SG0%d Rule-String: %s\r\n",sgix+1, sgString.c_str());

   sgString = psSGRule;
  
   XParts parts= sgString.split(",");
   hour1      = atol(parts.get_next());
   hour2      = atol(parts.get_next());
   var1       = atol(parts.get_next()); // SG-Ready Mode for heatpump !! ON/Auto for Bat
   var2       = atol(parts.get_next()); // cent for EPEX_LIMIT-Rules, kW for PV_LIMIT-Rules
   sgRuleMode = parts.get_next();

   //  example hour1=18(today), hour2=4(at next day)   --> hour1=18,hour2=28
   if (hour2 < hour1)
   {
    hour2 = hour2 + 24;
   }
   //debug_printf("RULE-String: %s\r\n", sgRuleMode.c_str());
   
   // ----- Test and set rule --------------------------------------------------------------------
   if ((hour1 >= 0 && hour1 < SG_HOURSIZE) && (hour2 >=0 && hour2 < SG_HOURSIZE) && (var1 > 0))
   {
      if (sgRuleMode.index_of("OFF") >=0)
      {
        // disable rule switching every hour
        debug_println("Rule OFF");
        rule = SG_RULE_OFF;
      }
      else
      if (sgRuleMode.index_of("FIX") == 0)
      {
        //debug_println("RULE: FIX");
        rule = SG_RULE_FIX;
      }
      else 
      if (sgRuleMode.index_of("EPEX_HIGHHOUR") >=0)
      {
         //debug_println("RULE: EPEX_HIGHHOUR");
         rule = SG_RULE_EPEX_HIGHHOUR;
      }
      else 
      if (sgRuleMode.index_of("EPEX_LOWHOUR") >= 0)
      {
         //debug_println("RULE: EPEX_LOWHOUR");
         rule = SG_RULE_EPEX_LOWHOUR;
      } 
      else 
      if (sgRuleMode.index_of("EPEX_LOWLIMIT") >= 0)
      {
         debug_println("RULE: EPEX_LOWLIMIT");
         rule = SG_RULE_EPEX_LOWLIMIT;
      } 
      else 
      if (sgRuleMode.index_of("EPEX_HIGHLIMIT") >= 0)
      {
         //debug_println("RULE: EPEX_HIGHLIMIT");
         rule = SG_RULE_EPEX_HIGHLIMIT;
      } 
      else
      if (sgRuleMode.index_of("PV_PREDICT") >= 0)
      {
         //debug_println("RULE: PV_PREDICT");
         rule = SG_RULE_PV_PREDICT;
      }
      else
      if (sgRuleMode.index_of("PV_PLUS") >= 0)
      {
         //debug_println("RULE: PV_PLUS");
         rule = SG_RULE_PV_PLUS;
      }
      else
      if (sgRuleMode.index_of("BAT_OFFSET") >= 0)
      {
         //debug_println("RULE: BAT_OFFSET");
         rule = SG_RULE_BAT_OFFSET;
      }
      else
      if (sgRuleMode.index_of("BAT_SET") >= 0)
      {
         //debug_println("RULE: BAT_SET");
         rule = SG_RULE_BAT_SET;
      }
      else
      {
        debug_println("*** unvalid SG rule");
        rule = SG_RULE_UNVALID;
        
       return false;
      }
   }
   else
   {
    debug_println("*** unvalid SG rule string")
    return false;
   }

   // ------------ rule Auswertung --------------------------------------------------------------------------------
   debug_printf("*** calcSGReadyTime SG%d, hour1:%d hour2:%d mode=%d  var2:%d  ",sgix, hour1, hour2, var1, var2);
   // ---------vvvvvvvvvvv-----------------------------------------------------------------------------------------
   if (rule == SG_RULE_OFF)
   {
     // no not switch every hour
     debug_println("*** bRule_OFF ***")
     bRule_OFF[sgix] = true;
     return true;
   }
   else
   if (rule == SG_RULE_FIX)
   {
    debug_printf("SG_RULE_FIX \r\n");
    for (size_t i = hour1; i <= hour2; i++)
    {
       smartgrid_hour_array[sgix][i].ivar1 = var1;
       smartgrid_hour_array[sgix][i].ivar2 = var2;
       smartgrid_hour_array[sgix][i].sgRule = SG_RULEMODE::SG_RULE_FIX;
    }  
   }
   else
   // ----------vvvvvvvvvvvvvvvvvvvv--------------vvvvvvvvvvvvvvvvvvvvvv-----------------------------
   if ((rule >= SG_RULE_EPEX_LOWHOUR) && (rule <= SG_RULE_EPEX_HIGHLIMIT))
   {
    for (size_t i = hour1; i <=hour2; i++)
    {
         debug_printf("epex_price[%d]:%d  limit:%d\r\n",i,unsorted_userhour_price[i], var2);
         if ((rule == SG_RULE_EPEX_HIGHLIMIT) && (unsorted_userhour_price[i] > var2*10))
         {
           smartgrid_hour_array[sgix][i].ivar1 = var1; // =SGready Mode
         }
         else
         if ((rule == SG_RULE_EPEX_LOWLIMIT) && (unsorted_userhour_price[i] < var2*10))
         {
           smartgrid_hour_array[sgix][i].ivar1 = var1; // = SGready Mode
         }
        smartgrid_hour_array[sgix][i].sgRule = SG_RULEMODE::SG_RULE_EPEX_HIGHLIMIT;
    }
    
    int tmp_hour = 0;
    GetSortedIndices2(unsorted_userhour_price, sorted_epexhour_price, hour1, hour2);
    // ---------vvvvvvvvvvvvvvvvvvvvv-----------------------------------------------------------------
    if (rule == SG_RULE_EPEX_HIGHHOUR)
    {
      if ((hour2 - hour1) > var2)
      {
        for (size_t i = (hour2-hour1); i > (hour2-hour1-var2); i--)
        {
          tmp_hour = sorted_epexhour_price[i];
          smartgrid_hour_array[sgix][tmp_hour].ivar1 = var1;
          smartgrid_hour_array[sgix][i].sgRule = SG_RULEMODE::SG_RULE_EPEX_HIGHHOUR;
        }
      }
      //tmp_hour = sorted_epexhour_price[(hour2-hour1)];  // last element
      //smartgrid_hour[tmp_hour].var1 = var1;
    }
    else
    // ---------vvvvvvvvvvvvvvvvvvvv------------------------------------------------------------------
    if (rule == SG_RULE_EPEX_LOWHOUR)
    {
      if ((hour2 - hour1) > var2)
      {
       for (size_t i = 0; i < var2; i++)
       {
          tmp_hour = sorted_epexhour_price[i];
          smartgrid_hour_array[sgix][tmp_hour].ivar1 = var1;
          smartgrid_hour_array[sgix][i].sgRule = SG_RULEMODE::SG_RULE_EPEX_LOWHOUR;
       }
      }
      //tmp_hour = sorted_epexhour_price[0]; // frist element
      //smartgrid_hour[tmp_hour].var1 = var1; 
    }
   }
   else
   // ---------vvvvvvvvvvvvvvv------------------------------------------------------------------------
   if (rule == SG_RULE_BAT_SET)
   {
    for (size_t i = hour1; i <= hour2; i++)
    {
       smartgrid_hour_array[sgix][i].ivar1 = var1;
       smartgrid_hour_array[sgix][i].sgRule = SG_RULEMODE::SG_RULE_BAT_SET;
    }  
   }
   else
   if (rule == SG_RULE_PV_PLUS) //// noch nicht fertig by JG !!!
   {
    debug_printf("set ivar1 SG_RULE_PV_PLUS: hour1:%d hour2:%d\r\n", hour1, hour2) 
    for (size_t i = hour1; i <= hour2; i++)
    {
       smartgrid_hour_array[sgix][i].sgRule = SG_RULEMODE::SG_RULE_PV_PLUS;
       smartgrid_hour_array[sgix][i].ivar1 = var1;
       smartgrid_hour_array[sgix][i].ivar2 = var2;
    } 
   }
   else
   // ---------vvvvvvvvvvvvvvv------------------------------------------------------------------------
   if (rule == SG_RULE_PV_PREDICT)
   {
    debug_printf("set ivar1 SG_RULE_PV_PREDICT: hour1:%d hour2:%d\r\n", hour1, hour2)
    for (size_t i = hour1; i <= hour2; i++)
    {
      if (getpvPredictkw(i) >= 4) // >= 4kW
      {
        smartgrid_hour_array[sgix][i].ivar1 = 4;
      }
      else
      if (getpvPredictkw(i) >= 3) // >=  3kW
      {
        smartgrid_hour_array[sgix][i].ivar1 = 3;
      }
      else
      if (getpvPredictkw(i) >= 2) // >=  2kW
      { 
        smartgrid_hour_array[sgix][i].ivar1 = 2;
      }
      else
      {
        smartgrid_hour_array[sgix][i].ivar1 = 1;
      }
      debug_printf("hour:%d pvPredkW:%d ivar1:%d\r\n", i, getpvPredictkw(i)  ,  smartgrid_hour_array[sgix][i].ivar1)
      smartgrid_hour_array[sgix][i].sgRule = SG_RULEMODE::SG_RULE_PV_PREDICT; 
    }
    debug_println();  
   }

   return true;
}


/// @brief 
/// @param ix 
/// @param hour 
/// @param var1 
/// @return 
bool SmartGrid::setHour_iVar1(uint8_t ix,  uint8_t hour, int var1)
{
  //uint8_t h = _pESP32ntp->getTimeInfo()->tm_hour;
  if (hour >= SG_HOURSIZE)
  {
    return false;
  }
  smartgrid_hour_array[ix][hour].ivar1 = var1;
  //debug_printf("sgready_settings[%d].%d\r\n", hour, var1);
  return true;
}

int SmartGrid::getHour_iVar1(uint8_t ix, uint8_t hour)
{
  if (hour >= SG_HOURSIZE)
  {
    return 0;
  }
  return smartgrid_hour_array[ix][hour].ivar1;
}


bool SmartGrid::setHour_iVar2(uint8_t ix, uint8_t hour, int var2)
{
  //uint8_t h = _pESP32ntp->getTimeInfo()->tm_hour;
  if (hour >= 24)
  {
    return false;
  }
  smartgrid_hour_array[ix][hour].ivar2 = var2;
  debug_printf("SmartGrid.SetHourVar2 hour[%d] var2[%d]\r\n", hour, var2);
  return true;
}


int SmartGrid::getHour_iVar2(uint8_t ix, uint8_t hour)
{
  return smartgrid_hour_array[ix][hour].ivar2;
}


#ifdef CALC_HOUR_ENERGYPRICE

#define MAX_COST_FILE_SIZE 600

/// @brief helper function
/// @param filename 
/// @param data 
/// @return true if ok
bool SmartGrid::saveCost(const char* filename, String  & data)
{
  fs::File cFile = myFS.open(filename, "w");
  if (!cFile) 
  {
    debug_println("ERROR: Failed to open config file for writing");
    return false;
  }
  cFile.print(data);
  cFile.close();
  debug_printf("%s saved!\r\n",filename);
 
  return true;
}

/// @brief helper function 
/// @param filenameSource 
/// @param filenameDest 
/// @return true if ok
bool SmartGrid::copyCost(const char* filenameSource, const char* filenameDest)
{
  fs::File fSource = myFS.open(filenameSource, "r");
  fs::File fDest   = myFS.open(filenameDest, "w");

  if (!fSource || !fDest) 
  {
    debug_printf("ERROR: Failed to open '%s' or '%s' \r\n", filenameSource, filenameDest);
    return false;
  }
 
  uint8_t buf[4];
  while( fSource.read( buf, 4) ) 
  {
     fDest.write( buf,4);
  }

  fSource.close();
  fDest.close();
  debug_printf("%s --> %s copied!\r\n",filenameSource, filenameDest);
  return true;
}
/// @brief  load and parse data from 'cost_akt_month.txt'
/// @return true if ok
bool SmartGrid::loadCost_monthday()
{
  fs::File cFile = myFS.open("/cost_akt_month.txt", "r");
  if (!cFile) 
  {
    debug_println("Failed to open cost_akt_month.txt file");
    return false;
  }

  char cbuf[MAX_COST_FILE_SIZE];
  XPString cStr(cbuf,sizeof(cbuf));

  char cbuftmp[10];
  XPString ctmp(cbuftmp,sizeof(cbuftmp));

  char cbufline[20];
  XPString cLine(cbufline,sizeof(cbufline));

  cStr = cFile.readString();
  cFile.close();

  if (cStr.index_of("day") < 1)
  {
    debug_println("** ERROR: unvalid data file");
    return false;
  }

  uint ipos1,ipos2=0;
  // monthday 1..31 !!!
  for (size_t i = 1; i <= 31; i++)
  {
    ctmp = "";
    ctmp.format((char*)"\n%02d;", i);
    ipos1 = cStr.index_of(ctmp);
    // for extradebugging
    /*
    debug_print("HEX: ");
    for (size_t i = 0; i < 50; i++)
    {
        debug_printf("%02x ", cStr[i]);
    }
    */

    //debug_printf("\r\ncost Day:%s  = ",ctmp.c_str());
    
    if ((ipos1 > 0) && (ipos1 < MAX_COST_FILE_SIZE))
    { 
      cLine = "0;0;0;";
      ipos2 = cStr.index_of(";\r\n", ipos1+1);
      if (ipos2 == -1) // if vs-code store EOL = '\n' ...cost me many hours of debugging
      {
        ipos2 = cStr.index_of(";\n", ipos1+1);
      }

      //debug_printf("pos1:%d, pos2:%d \r\n", ipos1,ipos2);
      if ((ipos2 < MAX_COST_FILE_SIZE) && (ipos2 > ipos1))
      {
        cStr.substring(cLine,ipos1+4, ipos2-ipos1+1-3);
      }
      else
      {
        debug_print("*** ERROR: wrong index in line");
      }
      //debug_printf("%s",cLine.c_str());
      char spartsbuf[10];
      XPString sparts(spartsbuf,sizeof(spartsbuf));
      XParts parts= cLine.split(";");
      sparts = parts.get_next();
      //debug_printf("parts1: %s  ", sparts.c_str());
      fixprice_monthday[i]= atof(sparts);
      debug_printf("fixprice Day:%02d: %.2f \r\n",i ,fixprice_monthday[i]);

      sparts = parts.get_next();
      //debug_printf("parts2: %s  ", sparts.c_str());
      flexprice_monthday[i] = atof(sparts);
      debug_printf("flexprice Day:%02d: %.2f \r\n", i, flexprice_monthday[i]);
    }
    debug_println();
  }
  delay(500);
  return true;
}

/// @brief save day data to month
/// @param akt_day 
/// @return 
bool SmartGrid::updateCost_monthday(uint8_t akt_day)
{
  char buftmp[20];
  XPString stmp(buftmp, sizeof(buftmp));

  String smdfile =  "\"day\";\"fixprice\";\"flexprice\";\r\n";
  for (size_t i = 1; i <= 31; i++)
  {
    stmp = "";
    stmp.format((char*)"%02d;", i);
    smdfile += stmp.c_str();
    stmp = "";
    stmp.format((char*)"%.2f;", getFixprice_monthday(i));
    smdfile += stmp.c_str();
    stmp = "";
    stmp.format((char*)"%.2f;\r\n", getFlexprice_monthday(i));
    smdfile += stmp.c_str();
  }

  debug_printf("updateCost_akt_month_day:\r\n", smdfile);
  return saveCost("/cost_akt_month.txt", smdfile);
}


/// @brief  load from 'cost_year.txt'
/// @return 
bool SmartGrid::loadCost_month()
{
  
  debug_println ("-------loadCost_month");
  File cFile = myFS.open("/cost_akt_year.txt", "r");
  if (!cFile) 
  {
    debug_println("Failed to open cost_akt_year.txt file");
    return false;
  }

  size_t size = cFile.size();
  if (size >= MAX_COST_FILE_SIZE)
  {
    debug_printf("*** ERROR: size of file to big:%d \n", size);
    return false;
  }

  char cbuf[MAX_COST_FILE_SIZE];
  XPString cStr(cbuf,sizeof(cbuf));

  char cbuftmp[10];
  XPString ctmp(cbuftmp,sizeof(cbuftmp));

  char cbufline[25];
  XPString cLine(cbufline,sizeof(cbufline));

  cStr = cFile.readString();
  cFile.close();

  int ipos1,ipos2=0;
  for (size_t i = 0; i <= 11; i++)
  {
    ctmp = "";
    ctmp.format((char*)"\n%02d;", i);
    ipos1 = cStr.index_of(ctmp);
    //debug_printf("cost Month:%s  = ",ctmp.c_str());
    
    if ((ipos1 > 0) && (ipos1 < MAX_COST_FILE_SIZE))
    { 
      cLine = "0;0;0;";
      ipos2 = cStr.index_of(";\r\n", ipos1+1);
      if (ipos2 == -1) // if vs-code store EOL = '\n' ...cost me many hours of debugging
      {
        ipos2 = cStr.index_of(";\n", ipos1+1);
      }

      //debug_printf("pos1:%d, pos2:%d \r\n", ipos1,ipos2);
      if ((ipos2 < MAX_COST_FILE_SIZE) && (ipos2 > ipos1))
      {
        cStr.substring(cLine,ipos1+4, ipos2-ipos1+1-3);
      }
      else
      {
        debug_print("*** ERROR: wrong index in line");
      }
      //debug_printf("%s",cLine.c_str());
      char spartsbuf[10];
      XPString sparts(spartsbuf,sizeof(spartsbuf));
      XParts parts= cLine.split(";");
      sparts = parts.get_next();
      //debug_printf("parts1: %s  ", sparts.c_str());
      fixprice_month[i]= atof(sparts);
      debug_printf("fixprice month:%02d: %.2f \r\n",i+1 ,fixprice_month[i]);

      sparts = parts.get_next();
      //debug_printf("parts2: %s  ", sparts.c_str());
      flexprice_month[i] = atof(sparts);
      debug_printf("flexprice month:%02d: %.2f \r\n", i+1, flexprice_month[i]);
    }
    debug_println();
  }
  delay(500);
  return true;
}

/// @brief save to 'cost_akt_month.txt'
/// @return 
bool SmartGrid::updateCost_month(uint8_t month)
{
  char buftmp[20];
  XPString stmp(buftmp, sizeof(buftmp));

  String smdfile =  "\"month\";\"fixprice\";\"flexprice\";\r\n";
  for (size_t i = 0; i <= 11; i++)
  {
    stmp = "";
    stmp.format((char*)"%02d;", i);
    smdfile += stmp.c_str();
    stmp = "";
    stmp.format((char*)"%.2f;", getFixprice_month(i));
    smdfile += stmp.c_str();
    stmp = "";
    stmp.format((char*)"%.2f;\r\n", getFlexprice_month(i));
    smdfile += stmp.c_str();
  }
  debug_printf("updateCost_akt_year_month:\r\n");
  return saveCost("/cost_akt_year.txt", smdfile);
}

float SmartGrid::getFlexprice_hour(uint8_t h)
{
  return flexprice_hour[h];
}

float SmartGrid::getFlexprice_monthday(uint8_t d)
{
  if (d == _looptime_now_tm->tm_mday)
  {
    return flexprice_monthday[d] + akt_flexprice;
  }
  return flexprice_monthday[d];
}

float SmartGrid::getFlexprice_month(uint8_t m)
{
  if (m == _looptime_now_tm->tm_mon)
  { 
    return flexprice_month[m] + akt_flexprice;
  }
  return flexprice_month[m];
}

// todo:
// Fixprice ... in Zukunft aus Wh und akt FixPrice bestimmen
float SmartGrid::getFixprice_hour(uint8_t h)
{
  return fixprice_hour[h];
}

float SmartGrid::getFixprice_monthday(uint8_t d)
{
  if (d == _looptime_now_tm->tm_mday)
  {
   return fixprice_monthday[d] + akt_fixprice;
  }
  return fixprice_monthday[d];
}

float SmartGrid::getFixprice_month(uint8_t m)
{
  if (m == _looptime_now_tm->tm_mon)
  {
   return fixprice_month[m] + akt_fixprice;
  }
  return fixprice_month[m];
}



/// @brief calc akt fix and flex price
/// @param time 
/// @param akt_kwhNet 
 static uint8_t  last_HourPrice = 99;
void SmartGrid::calcHourPrice(time_t* time, float _akt_kwhInNet)
{
 
  if ((_akt_kwhInNet < 100) || (_akt_kwhInNet >= 99999))
  {
    debug_println("*** calcHourPrice: no valid Wh value");
    return;
  }

  struct tm *now_tm = localtime(time);
  uint8_t akt_hour = now_tm->tm_hour;
  uint8_t akt_monthday = now_tm->tm_mday;
  uint8_t akt_month = now_tm->tm_mon;

  if (akt_monthday == 0)
  {
     debug_println("*** calcHourPrice: no valid time");
    return;
  }

  /* 2024-04-13 init 'cost_akt_month.txt' with empty data every new month */
  if (akt_monthday==1 && akt_hour ==00 && now_tm->tm_min < 5)
  {
    copyCost("/cost_akt_month_0.txt", "/cost_akt_month.txt");
    /*
    fs::File f0 = myFS.open("cost_akt_month_0.txt", "r");
    if (f0) 
    {
      fs::File f1 = myFS.open("cost_akt_month.txt","w");
      uint8_t buf[4];
      while( f0.read( buf, 4) ) 
      {
       f1.write( buf,4);
      }
     f0.close();
     f1.close();
    }
    */
  }

  //debug_printf("akt_hour:%d last_hour:%d\r\n",akt_hour,last_hour); 
  if (last_HourPrice != akt_hour) 
  {
    updateCost_monthday(akt_monthday);
    updateCost_month(akt_month);
    if (last_HourPrice < 24)  // 24 is for 1-day history not for dayahead !
    {
     if (akt_hour==0)
     {
        for (size_t i = 0; i < 24; i++) // 24 for 1-day history
        {
        flexprice_hour[i] = 0;
        fixprice_hour[i]  = 0;
        }

        if ((akt_month == 0) && (akt_monthday == 1))
        {
          for (size_t m = 1; m < 32; m++)
          {
            flexprice_monthday[m] = 0;
            fixprice_monthday[m] = 0;
            sg_wh_netin_history.monthday[m] = 0; // todo wh calculation
          }

          for (size_t j = 0; j < 12; j++)
          {
            flexprice_month[j] = 0;
            fixprice_month[j]  = 0;
            sg_wh_netin_history.month[j] = 0; // todo wh calculaton
          } 
        }
     }

     //flexprice_hour[akt_hour]         += flexprice_hour[last_hour];
     //flexprice_sum                    += flexprice_hour[last_hour];
     flexprice_monthday[akt_monthday] += flexprice_hour[last_HourPrice];
     flexprice_month[akt_month]       += flexprice_hour[last_HourPrice];

     //fixprice_hour[akt_hour]          += fixprice_hour[last_hour];
     //fixprice_sum                     += fixprice_hour[last_hour];
     fixprice_monthday[akt_monthday]  += fixprice_hour[last_HourPrice];
     fixprice_month[akt_month]        += fixprice_hour[last_HourPrice];
     sg_wh_netin_history.monthday[akt_monthday] += sg_wh_netin_history.hour[last_HourPrice]; 
     sg_wh_netin_history.month[akt_month]       += sg_wh_netin_history.hour[last_HourPrice];

     hour_kwhIn_start = _akt_kwhInNet; 
     last_HourPrice = akt_hour;
   }
   else
   {
      // init
      debug_println("*** init flexprice_hour and fix_price_hour");
      hour_kwhIn_start = _akt_kwhInNet;
      last_HourPrice = akt_hour;
      for (size_t i = 0; i < 24; i++) // 24 for 1-day history
      {
        flexprice_hour[i] = 0;
        fixprice_hour[i]  = 0;
        sg_wh_netin_history.hour[i] = 0;
      }
   }
 } // last_hour != akt_hour

  debug_println("----------------------------------------");
  debug_printf("akt_hour:%d akt_day:%d akt_month:%d\r\n", akt_hour, akt_monthday, akt_month);
  debug_printf("Akt.      kWh     : %.4f\r\n",_akt_kwhInNet);
  debug_printf("hourstart kWh: %.4f\r\n", hour_kwhIn_start);
  debug_println("----------------------------------------");
 
if (_akt_kwhInNet > hour_kwhIn_start)
{
    akt_flexprice = ((_akt_kwhInNet - hour_kwhIn_start) * getUserkWhPrice(akt_hour)) / 100;
    akt_fixprice  = ((_akt_kwhInNet  -hour_kwhIn_start) * getUserkWhFixPrice()) / 100;
   
    flexprice_hour[akt_hour] = akt_flexprice;
    fixprice_hour[akt_hour]  = akt_fixprice;
    sg_wh_netin_history.hour[akt_hour] = (_akt_kwhInNet* 1000) - (hour_kwhIn_start*1000); // wh calculation
}
 
  /*
  debug_printf("hour kWh      : %.2f \r\n",akt_kwh - hourprice_kwh_start);
  debug_printf("hour price    : %.2f ct\r\n\r\n",getUserkWhPrice(akt_hour));
  debug_printf("akt_flexprice : %.2f Euro\r\n ",akt_flexprice);
  debug_printf("FlexPrice_hour: %.2f Euro\r\n ",flexprice_hour[akt_hour]);
  debug_printf("FlexPrice_day : %.2f Euro\r\n",flexprice_monthday[akt_monthday]);
  debug_printf("FlexPrice_sum : %.2f Euro\r\n",flexprice_month[akt_month]); 
  */

}
#endif

/// @brief calc akt fix and flex price
/// @param time 
/// @param akt_kwhNet 
/// 2.11.2026: Erweiterung auf OutNet (=ins Netz eingespeiste Leistung)

static uint8_t  lasthour_calcHourkWh = 99;
void SmartGrid::calcHourkWh(time_t* time, float _akt_kwhInNet, float _akt_kwhOutNet)
{
 
  if ((_akt_kwhInNet < 100) || (_akt_kwhInNet >= 99999))
  {
    debug_println("*** calcHourPrice: no valid Wh value");
    return;
  }

  struct tm *now_tm = localtime(time);
  //uint8_t akt_min  = now_tm->tm_min;
  uint8_t akt_hour = now_tm->tm_hour;
  uint8_t akt_monthday = now_tm->tm_mday;
  uint8_t akt_month = now_tm->tm_mon;

  if (akt_monthday == 0)
  {
     debug_println("*** calcHourPrice: no valid time");
    return;
  }

 
  //debug_printf("akt_hour:%d last_hour:%d\r\n",akt_hour,last_hour); 
  if (lasthour_calcHourkWh!= akt_hour) 
  {
    
    if (lasthour_calcHourkWh < 24)  // 24 is for 1-day history not for dayahead !
    {
     if (akt_hour==0)
     {
        for (size_t i = 0; i < 24; i++) // 24 for 1-day history
        {
         //flexprice_hour[i] = 0;
         //fixprice_hour[i]  = 0;
         sg_wh_netin_history.hour[i]  = 0;
         sg_wh_netout_history.hour[i] = 0;
        }

     }

     //flexprice_hour[akt_hour]         += flexprice_hour[last_hour];
     //flexprice_sum                    += flexprice_hour[last_hour];
     //flexprice_monthday[akt_monthday] += flexprice_hour[last_HourPrice];
     //flexprice_month[akt_month]       += flexprice_hour[last_HourPrice];

     //fixprice_hour[akt_hour]          += fixprice_hour[last_hour];
     //fixprice_sum                     += fixprice_hour[last_hour];
     //fixprice_monthday[akt_monthday]  += fixprice_hour[last_HourPrice];
     //fixprice_month[akt_month]        += fixprice_hour[last_HourPrice];

     sg_wh_netin_history.monthday[akt_monthday] += sg_wh_netin_history.hour[lasthour_calcHourkWh];
     sg_wh_netin_history.month[akt_month]       += sg_wh_netin_history.hour[lasthour_calcHourkWh];

     sg_wh_netout_history.monthday[akt_monthday] += sg_wh_netout_history.hour[lasthour_calcHourkWh];
     sg_wh_netout_history.month[akt_month]       += sg_wh_netout_history.hour[lasthour_calcHourkWh];

     hour_kwhIn_start  = _akt_kwhInNet; 
     hour_kwhOut_start = _akt_kwhOutNet;
     lasthour_calcHourkWh = akt_hour;
   }
   else
   {
      // init
      debug_println("*** init flexprice_hour and fix_price_hour");
      hour_kwhIn_start = _akt_kwhInNet;
      hour_kwhOut_start= _akt_kwhOutNet;
      lasthour_calcHourkWh = akt_hour;
      for (size_t i = 0; i < 24; i++) // 24 for 1-day history
      {
        //flexprice_hour[i] = 0;
        //fixprice_hour[i]  = 0;
        sg_wh_netin_history.hour[i] = 0; // todo wh calculation
      }
   }


 } // last_hour != akt_hour

  
  debug_println("----------------------------------------");
  debug_printf("akt_hour:%d akt_day:%d akt_month:%d\r\n", akt_hour, akt_monthday, akt_month);
  debug_printf("Akt.      kWh     : %.4f\r\n",_akt_kwhInNet);
  debug_println("----------------------------------------");
 
  if (_akt_kwhInNet > hour_kwhIn_start)
  {
    //akt_flexprice = ((akt_kwhNet - hour_kwh_start) * getUserkWhPrice(akt_hour)) / 100;
    //akt_fixprice  = ((akt_kwhNet  -hour_kwh_start) * getUserkWhFixPrice()) / 100;
   
    //flexprice_hour[akt_hour] = akt_flexprice;
    //fixprice_hour[akt_hour]  = akt_fixprice;
    sg_wh_netin_history.hour[akt_hour] = (_akt_kwhInNet* 1000) - (hour_kwhIn_start*1000); // wh calculation
  }

  if (_akt_kwhOutNet > hour_kwhOut_start)
  {
     sg_wh_netout_history.hour[akt_hour] = (_akt_kwhOutNet* 1000) - (hour_kwhOut_start*1000); // wh calculation
  }
 
  /*
  debug_printf("hour kWh      : %.2f \r\n",akt_kwh - hour_kwh_start);
  debug_printf("hour price    : %.2f ct\r\n\r\n",getUserkWhPrice(akt_hour));
  debug_printf("akt_flexprice : %.2f Euro\r\n ",akt_flexprice);
  debug_printf("FlexPrice_hour: %.2f Euro\r\n ",flexprice_hour[akt_hour]);
  debug_printf("FlexPrice_day : %.2f Euro\r\n",flexprice_monthday[akt_monthday]);
  debug_printf("FlexPrice_sum : %.2f Euro\r\n",flexprice_month[akt_month]); 
  */
}


float SmartGrid::getkwh_netout_hour(uint8_t h)
{
  return sg_wh_netout_history.hour[h] / 1000.0;
}

float SmartGrid::getkwh_netin_hour(uint8_t h)
{
  return sg_wh_netin_history.hour[h] / 1000.0;
}


float SmartGrid::getkwh_netin_monthday(uint8_t md)
{
  return sg_wh_netin_history.monthday[md] / 1000.0;
}

float SmartGrid::getkwh_netin_monthday_akt()
{
  if (_looptime_now_tm != NULL)
  {
    return sg_wh_netin_history.monthday[_looptime_now_tm->tm_mday];
  }
  else
  {
    return 0;
  }
}

float SmartGrid::getkwh_netout_monthday(uint8_t md)
{
  return sg_wh_netout_history.monthday[md] / 1000.0;
}

float SmartGrid::getkwh_netout_monthday_akt()
{
  if (_looptime_now_tm != NULL)
  {
   return sg_wh_netout_history.monthday[_looptime_now_tm->tm_mday];
  }
  else
  {
    return 0;
  }
}

#ifdef CALC_HOUR_PV
float SmartGrid::getkwh_pv_hour(uint8_t h)
{
  return sg_wh_pv_history.hour[h] / 1000.0;
}

static uint8_t  last_HourPV = 99;
static uint8_t  lastmin_calcMean = 99;
/// @brief calc akt fix and flex price
/// @param time 
/// @param akt_whNet !! Value in Wh !! *NOT* kWh !!
void SmartGrid::calcHourPV(time_t* time, uint32_t akt_watt, uint32_t akt_whPV, uint32_t akt_whNetOut)
{
  struct tm *now_tm = localtime(time);
  uint8_t akt_min  = now_tm->tm_min;
  uint8_t akt_hour = now_tm->tm_hour;
  uint8_t akt_monthday = now_tm->tm_mday;
  uint8_t akt_month = now_tm->tm_mon;

  if (akt_monthday == 0)
  {
     debug_println("*** calcHourPrice: no valid time");
    return;
  }

  if (lastmin_calcMean != akt_min)
  {
    lastmin_calcMean = akt_min;
    updatepvMean(akt_watt);
    debug_printf("[SGready] PV-Mean: %dWatt\r\n", getpvMean());
    AsyncWebLog.printf("[SGready] PV-Mean: %dWatt\r\n", getpvMean());
  }

  //debug_printf("akt_hour:%d last_hour:%d\r\n",akt_hour,last_hour); 
  if (last_HourPV != akt_hour) 
  {
    //updateCost_monthday(akt_monthday);
    //updateCost_month(akt_month);
    if (last_HourPV < 24)  // 24 is for 1-day history not for dayahead !
    {
     if (akt_hour < 5) // befor 5h = "0"
     {
        for (size_t i = 0; i < 24; i++) // 24 for 1-day history
        {
         sg_wh_pv_history.hour[i]     = 0;
         sg_wh_netout_history.hour[i] = 0;
        }
     }
   
     // todo:
     //sg_wh_pv_history.monthday[akt_monthday] += sg_wh_pv_history.hour[last_HourPV]; 
     //sg_wh_pv_history.month[akt_month]       += sg_wh_pv_history.hour[last_HourPV];

     //sg_wh_netout_history.monthday[akt_monthday] += sg_wh_netout_history.hour[last_HourPV];
     //sg_wh_netout_history.month[akt_month]       += sg_wh_netout_history.hour[last_HourPV];

     hour_pv_wh_start     = akt_whPV; 
     hour_netout_wh_start = akt_whNetOut;
     last_HourPV = akt_hour;
    }
    else
    {
      // startup init
      debug_println("*** init  PV and NetOut history");
      hour_pv_wh_start = akt_whPV;
      hour_netout_wh_start = akt_whNetOut;
      last_HourPV = akt_hour;
      for (size_t i = 0; i < 24; i++) // 24 for 1-day history
      {
        sg_wh_pv_history.hour[i] = 0; 
        sg_wh_netout_history.hour[i] = 0;
      }
    }
 } // last_HourPv != akt_hour

  /**/
  debug_println("----------------------------------------");
  debug_printf("hour_pv_wh_start: %d\r\n",akt_whPV);
  debug_printf("akt_whPV        : %d\r\n", akt_whPV );
 

  /*
  debug_println("----------------------------------------");
  debug_printf("akt_hour:%d akt_day:%d akt_month:%d\r\n", akt_hour, akt_monthday, akt_month);

  debug_printf("Akt. kwh  : %.4f\r\n",akt_kwh);
  debug_printf("  wh_start: %.4f\r\n", hour_kwh_start);
  */

 if ((akt_whPV > hour_pv_wh_start) && (akt_whPV > 0))
 {
    sg_wh_pv_history.hour[akt_hour]     = akt_whPV - hour_pv_wh_start; 
    //sg_wh_netout_history.hour[akt_hour] = akt_whNetOut - hour_netout_wh_start;
 }
 
 debug_printf("sg_wh_history.hour[%d]: %d\r\n", akt_hour, sg_wh_netin_history.hour[akt_hour]);
 debug_println("----------------------------------------");
 
}
#endif

// Alternative day-ahead API
// Awattar:
// doku: 
// https://loxwiki.atlassian.net/wiki/spaces/LOX/pages/1522696197/Anbinden+der+aWATTar+hourly+API

// für test im Browser:
// https://api.awattar.de/v1/marketdata  (von jetzt +24h)
// https://api.awattar.de/v1/marketdata?start=1737068400000 (Start unix-timestamp milisec +24h)
// https://api.awattar.de/v1/marketdata?start=2026-09-15 (15.09.2026 Start = 0:00      )


/* Daten-Beispiel 10.6.2024
{
  "object": "list",
  "data": [
    {                                     // 0:00
      "start_timestamp": 1749506400000,   
      "end_timestamp": 1749510000000,
      "marketprice": 86.65,
      "unit": "Eur/MWh"
    },
    {                                    // 1:00
      "start_timestamp": 1749510000000,
      "end_timestamp": 1749513600000,
      "marketprice": 78.07,
      "unit": "Eur/MWh"
    },

    ...

       {                                // 22:00
      "start_timestamp": 1749585600000,
      "end_timestamp": 1749589200000,
      "marketprice": 97.94,
      "unit": "Eur/MWh"
    },
    {                                  // 23:00
      "start_timestamp": 1749589200000,
      "end_timestamp": 1749592800000,
      "marketprice": 85.31,
      "unit": "Eur/MWh"
    }
  ],
  "url": "/de/v1/marketdata"
}


// als yaml-Daten:
// https://api.awattar.de/v1/marketdata/current.yaml
date_now_day: 5
date_now_month: 6
date_now_year: 2026
date_start: 2026-06-05 00:00:00
date_end: 2026-06-05 23:59:59
price_low: 2.72000
price_high: 18.93600
price_median: 9.35450
price_average: 10.03650
price_current: 3.80100
price_unit: Cent/kWh
price_threshold_00: 2.72000
price_threshold_01: 3.41800
price_threshold_02: 3.80100
price_threshold_03: 4.52100
price_threshold_04: 7.08300
price_threshold_05: 7.25600
price_threshold_06: 7.94500
price_threshold_07: 8.07000
price_threshold_08: 8.34500
price_threshold_09: 8.50300
price_threshold_10: 8.61200
price_threshold_11: 8.98300
price_threshold_12: 9.72600
price_threshold_13: 9.83000
price_threshold_14: 10.42500
price_threshold_15: 11.38200
price_threshold_16: 11.49000
price_threshold_17: 11.86200
price_threshold_18: 12.89000
price_threshold_19: 15.05000
price_threshold_20: 15.20600
price_threshold_21: 16.91400
price_threshold_22: 17.90800
price_threshold_23: 18.93600
data_price_hour_rel_-15_amount: 8.07000
data_price_hour_abs_00_amount: 8.07000
data_price_hour_rel_-14_amount: 7.94500
data_price_hour_abs_01_amount: 7.94500
data_price_hour_rel_-13_amount: 8.34500
data_price_hour_abs_02_amount: 8.34500
data_price_hour_rel_-12_amount: 8.50300
data_price_hour_abs_03_amount: 8.50300
data_price_hour_rel_-11_amount: 8.98300
data_price_hour_abs_04_amount: 8.98300
data_price_hour_rel_-10_amount: 9.72600
data_price_hour_abs_05_amount: 9.72600
data_price_hour_rel_-09_amount: 11.49000
data_price_hour_abs_06_amount: 11.49000
data_price_hour_rel_-08_amount: 11.86200
data_price_hour_abs_07_amount: 11.86200
data_price_hour_rel_-07_amount: 11.38200
data_price_hour_abs_08_amount: 11.38200
data_price_hour_rel_-06_amount: 9.83000
data_price_hour_abs_09_amount: 9.83000
data_price_hour_rel_-05_amount: 8.61200
data_price_hour_abs_10_amount: 8.61200
data_price_hour_rel_-04_amount: 7.08300
data_price_hour_abs_11_amount: 7.08300
data_price_hour_rel_-03_amount: 4.52100
data_price_hour_abs_12_amount: 4.52100
data_price_hour_rel_-02_amount: 3.41800
data_price_hour_abs_13_amount: 3.41800
data_price_hour_rel_-01_amount: 2.72000
data_price_hour_abs_14_amount: 2.72000
data_price_hour_rel_+00_amount: 3.80100
data_price_hour_abs_15_amount: 3.80100
data_price_hour_rel_+01_amount: 7.25600
data_price_hour_abs_16_amount: 7.25600
data_price_hour_rel_+02_amount: 10.42500
data_price_hour_abs_17_amount: 10.42500
data_price_hour_rel_+03_amount: 12.89000
data_price_hour_abs_18_amount: 12.89000
data_price_hour_rel_+04_amount: 15.05000
data_price_hour_abs_19_amount: 15.05000
data_price_hour_rel_+05_amount: 17.90800
data_price_hour_abs_20_amount: 17.90800
data_price_hour_rel_+06_amount: 18.93600
data_price_hour_abs_21_amount: 18.93600
data_price_hour_rel_+07_amount: 16.91400
data_price_hour_abs_22_amount: 16.91400
data_price_hour_rel_+08_amount: 15.20600
data_price_hour_abs_23_amount: 15.20600

---------------- ARDUINOJSON CODE -----------------------------------------------
// char* input;
// size_t inputLength; (optional)

StaticJsonDocument<2048> doc;

DeserializationError error = deserializeJson(doc, input, inputLength);

if (error) {
  Serial.print("deserializeJson() failed: ");
  Serial.println(error.c_str());
  return;
}

const char* object = doc["object"]; // "list"

for (JsonObject data_item : doc["data"].as<JsonArray>()) {

  long long data_item_start_timestamp = data_item["start_timestamp"]; // 1737068400000, 1737072000000, ...
  long long data_item_end_timestamp = data_item["end_timestamp"]; // 1737072000000, 1737075600000, ...
  float data_item_marketprice = data_item["marketprice"]; // 118.87, 118.39, 115.71, 114.72, 115.48, ...
  const char* data_item_unit = data_item["unit"]; // "Eur/MWh", "Eur/MWh", "Eur/MWh", "Eur/MWh", ...

}

const char* url = doc["url"]; // "/de/v1/marketdata"

------------------------------------------------------------------------------------
*/
#ifdef API_AWATTAR

/*
// neu nach Tarifblatt
float SmartGrid::berechneTadoPreis(float dayaheadMWh) {

  //float priceCtKwh = ((dayaheadMWh/10.0) *1.03) + 1.5;
  float priceCtKwh = (dayaheadMWh/10.0) * 1.19;
  //float tadoPlus   = 1.785; // tado Aufschlag inc. MwSt
  //float netzEntg   = 6.700; // Netzentgelt
  //float abgaben    = 7.516; // Umlagen, Abgaben, Steuern
  //                                  => 16.001 =======
  float bruttoPreis = priceCtKwh + 1.785 + 6.700+ 7.516;
  return bruttoPreis;
}
*/

/*
inline long get_gmtoff() {
    time_t now = time(NULL);
    struct tm tm_local = *localtime(&now);
    struct tm tm_utc   = *gmtime(&now);
    
    // Convert both back using mktime (which assumes local time)
    // The difference will be your exact UTC offset in seconds
    time_t time_local = mktime(&tm_local);
    time_t time_utc   = mktime(&tm_utc);
    
    return time_local - time_utc; 
}
*/    

/// @brief String für UTC-Startzeit erstellen
/// @return 
String start_time_utic()
{
  time_t now = time(NULL);
  struct tm tm_local = *localtime(&now);
  struct tm tm_utc   = *gmtime(&now);

  time_t time_local = mktime(&tm_local);
  time_t time_utc   = mktime(&tm_utc);
    
  long time_gmoffset = time_local - time_utc;

  // Set Data-Time String for GET
  // Aktuelle lokale Epochensekunden holen
  time_t jetzt_sekunden = mktime(&tm_local);
  // Sekunden abziehen, die seit Mitternacht vergangen sind
  time_t mitternacht_sekunden = jetzt_sekunden - (tm_local.tm_hour * 3600 + tm_local.tm_min * 60 + tm_local.tm_sec);
  // In aWATTar-Format konvertieren (Millisekunden auf UTC-Basis)
  // Da mktime() bereits die lokale Zeitzone einbezieht, müssen wir den UTC-Offset korrigieren
  // timeinfo.tm_gmtoff gibt es nicht bei Arduino, somit müssen wir es selbtst berechnen, dieser enthält den aktuellen Offset in Sekunden (Winter +3600, Sommer +7200)
  time_t mitternacht_utc_sekunden = mitternacht_sekunden - time_gmoffset;
  long long awattar_start_timestamp = (long long)mitternacht_utc_sekunden * 1000;
  // -----------------------------------------------------------
  return String (awattar_start_timestamp);

}

bool SmartGrid::downloadWebData(time_t* t_now, bool next)
{
  WiFiClientSecure httpsclient; // 9.01.2025 jetzt hier local
  String sRawEPEX = "";
  //bool bNextDay = false;
  struct tm *now_tm = localtime(t_now);


  char output_day[14] = {0};

  String sUTCToday = "";
 
  // Set Data-Time String for GET
  // day-ahead !!
  if (next)
  {
    time_t nextday = *t_now + 86400;
    struct tm *nextday_tm = localtime(&nextday);
    strftime(output_day, sizeof(output_day), "%Y-%m-%d", nextday_tm);
    sDateNext = output_day;
    debug_printf("\r\n--> downloadWebData nexday: %s\r\n", sDateNext);

    sDateNext = String(nextday * 1000);
    debug_printf("\r\n--> unix-timestamp %s\r\n", sDateNext);
    sDateNext.toCharArray(output_day, sDateNext.length());
  }
  // today
  else
  {
  
    //time_t dayahead = *t_now - 86400;
    //struct tm *dayahead_tm = localtime(&dayahead);
    //strftime(output_day, sizeof(output_day), "%Y-%m-%d", dayahead_tm);
    //struct tm *today_tm = localtime(t_now);
    //strftime(output_day, sizeof(output_day), "%Y-%m-%d", today_tm);

    sUTCToday = start_time_utic();
    debug_printf("\r\n--> downloadWebData today: %s\r\n", sUTCToday);
    //sDateToday.toCharArray(output_day, sDateToday.length());
  }

  
   String sget = "GET /v1/marketdata?start="; 
         //sget += sDateToday;
         sget += sUTCToday;
         // sget += " HTTP/1.1";
        sget += " HTTP/1.1\r\n";
        sget += "Host:api.awattar.de\r\n"; 
  //AsyncWebLog.println(sget);
  debug_print("\r\n--> downloadWebData URL: ")
  debug_println(sget);
  delay(500);
  
  httpsclient.setInsecure();
  //httpsclient.setTimeout(1); 
#ifdef ESP32
  //httpsclient.setHandshakeTimeout(1);
#endif
  debug_printf("\nStart connection to:  %s \r\n", _sHosturl.c_str());
  if (!httpsclient.connect(_sHosturl.c_str(), 443))
  {
    Serial.println("Connection failed!");
    return false;
  }
  else 
  {
    debug_printf("Connected to: %s \r\n",_sHosturl.c_str());
    httpsclient.println(sget);
    //httpsclient.println("Connection: close");
    httpsclient.println();

    while (httpsclient.connected()) 
    {
      String line = httpsclient.readStringUntil('\n');
      if (line == "\r") {
        debug_println("headers received");
        break;
      }
    }
    sRawEPEX = "";
    // if there are incoming bytes available
    // from the server, read them and print them:
    while (httpsclient.available()) 
    {
      char c = httpsclient.read();
      sRawEPEX += c;
      debug_write(c);
    }
  }

  JsonDocument doc;
  DeserializationError error = deserializeJson(doc, sRawEPEX.c_str(), sRawEPEX.length());

  
  if (error) {
    debug_print("deserializeJson() failed: ");
    debug_println(error.c_str());
    return false;
  }

  int i = 0; 
  debug_print("\r\n marketprice: \r\n")
  //debug_print("\r\n userprice_cent: ");
  for (JsonObject data_item : doc["data"].as<JsonArray>()) 
  {
   
   float fprice = data_item["marketprice"]; // 118.87, 118.39, 115.71, 114.72, 115.48, ...
   debug_printf("%d: %4.2f\r\n",i, fprice);
   //float fpriceUser = calcUserkWhPrice(fprice);
   float fpriceUser = calcUserkWhPrice(fprice);  
   if (i < 48)
   {
    unsorted_userhour_price[i] = round(fpriceUser*10.0); // wegen Rundungsfehler *10!
    //debug_printf("%d,",unsorted_userhour_price[i]);
   }
   i++;
  }
  // schmutziger Bugfix !!
  //unsorted_userhour_price[0]= unsorted_userhour_price[2];
  //unsorted_userhour_price[1]= unsorted_userhour_price[2];
  debug_print("\r\n");

 return true;
}
#endif


// by JG: ab 01.10.2025 15min Preise !!!
/// ******* get actual Price form EPEX ****************************
/// @brief  open HTTP-Client GET data from "api.energy-charts.info"
/*
bool SmartGrid::downloadWebData(time_t* t_now, bool next)
{
  WiFiClientSecure httpsclient; // 9.01.2025 jetzt hier local
  String sRawEPEX = "";
  //bool bNextDay = false;
  struct tm *now_tm = localtime(t_now);

  char output_day[11];
 
  // Set Data-Time String for GET
  // day-ahead !!
  if (next)
  {
    time_t nextday = *t_now + 86400;
    struct tm *nextday_tm = localtime(&nextday);
    strftime(output_day, sizeof(output_day), "%G-%m-%d", nextday_tm);
    sDateNext = output_day;
    debug_printf("\r\n--> downloadWebData nexday: %s\r\n", sDateNext);
  }
  // today
  else
  {
     strftime(output_day, sizeof(output_day), "%G-%m-%d", now_tm);
     sDateToday = output_day;
     debug_printf("\r\n--> downloadWebData today: %s\r\n", sDateToday);
  }
 
  //    ( datum aktuell ersetzten ! )
  //String sget = "GET /price?bzn=DE-LU&start=" + String(output_nextday) + "T00%3A00%2B01%3A00&end=" + String(output_nextday) + "T23%3A45%2B01%3A00 HTTP/1.1";
  // für test im Browser: 
  // https://api.energy-charts.info/price?bzn=DE-LU&start=2025-01-10  

  // neu nur den Tag eingeben
  String sget = "GET /price?bzn=DE-LU&start="; 
         sget += output_day;
         sget += " HTTP/1.1";
  //AsyncWebLog.println(sget);
  debug_println(sget);
  delay(500);
  httpsclient.setInsecure();
  httpsclient.setTimeout(1); 
  httpsclient.setHandshakeTimeout(1);
  debug_printf("\nStart connection to:  %s \r\n", _sHosturl.c_str());
  if (!httpsclient.connect(_sHosturl.c_str(), 443))
  {
    Serial.println("Connection failed!");
    return false;
  }
  else 
  {
    debug_printf("Connected to: %s \r\n",_sHosturl.c_str());
    httpsclient.println(sget);
    httpsclient.println("Host: api.energy-charts.info");
    //httpsclient.println("Connection: close");
    httpsclient.println();

    while (httpsclient.connected()) 
    {
      String line = httpsclient.readStringUntil('\n');
      if (line == "\r") {
        debug_println("headers received");
        break;
      }
    }
    sRawEPEX = "";
    // if there are incoming bytes available
    // from the server, read them and print them:
    while (httpsclient.available()) 
    {
      char c = httpsclient.read();
      sRawEPEX += c;
      debug_write(c);
    }
   
    //httpsclient.println("Connection: close");
    //httpsclient.println();
    //httpsclient.flush();
    delay(200);

    httpsclient.stop();
    debug_println();
    int start_price = sRawEPEX.indexOf("price")+8;
    int end_price   = sRawEPEX.indexOf("]",start_price);

    //
    //{"license_info":"CC BY 4.0 (creativecommons.org/licenses/by/4.0) from Bundesnetzagentur | SMARD.de",
    //"unix_seconds":[1714773600,1714777200,1714780800,1714784400,1714788000,1714791600,1714795200,1714798800,1714802400,1714806000,1714809600,1714813200,1714816800,1714820400,1714824000,1714827600,1714831200,1714834800,1714838400,1714842000,1714845600,1714849200,1714852800,1714856400],
    //"price":[90.8,87.79,86.26,87.72,90.64,98.34,94.19,90.02,78.48,62.38,41.17,31.18,24.93,14.53,13.34,26.03,63.62,79.36,98.01,121.92,135.4,113.56,90.26,83.6],
    //"unit":"EUR/MWh","deprecated":false}
        
    // by JG:  Anpassung für 48h 
    if (next)
    {
       sHourValueNext = sRawEPEX.substring(start_price, end_price);
       if (((sHourValueNext.indexOf("t available")) > 0) || (sHourValueNext.length() < 100))
       {
         sHourValueNext = "999,999,999,999,999,999,999,999,999,999,999,999,999,999,999,999,999,999,999,999,999,999,999,999";
       }
       int pos1 = 0;
       int pos2 = 0;
      for (size_t i = 24; i < 48; i++) // Achtung hier start bei 24 !!
      {
        pos2 = sHourValueNext.indexOf(',', pos1+1);
        //String s = epex.substring(pos1,pos2);

        //debug_printf("EPEX-String:pos1=%d, pos2=%d  :",pos1,pos2);
        //debug_println(s);
        //debug_printf("EPEX-String %d: %s\r\n",i, s.c_str());
        float fprice =  sHourValueNext.substring(pos1,pos2).toFloat(); 
        //debug_printf("Epex-Raw  hour:%d:  price: %f\r\n",i,fprice);
        float fpriceUser = calcUserkWhPrice(fprice);
        //fprice =  ((fprice / 10.0) + fprice*0.019) + 17.51;
        unsorted_userhour_price[i] = int16_t(fpriceUser*10); // wegen Rundungsfehler *10!
        pos1 = pos2+1;
      }
    }
    else
    {
      
      sHourValueToday = sRawEPEX.substring(start_price, end_price);

      // TEST 
      //calc1hMiddlefrom15mDayAhead(sHourValueToday.c_str());

      sHourValueNext = "";
      int pos1 = 0;
      int pos2 = 0;
      
      
      //if (now_tm->tm_hour < 14)
      //{
      //   sHourValueNext = "";
      //   for (size_t i = 24; i < SG_HOURSIZE; i++)
      //   {
      //    sHourValueNext += "999";
      //    if (i < SG_HOURSIZE-1)
      //    {sHourValueNext += ",";};
      //    unsorted_userhour_price[i] = 999;
      //    setHourVar1(i,0);
      //   }
      //}
      
     
      for (size_t i = 0; i < 24; i++) // Achtung hier 24 !!
      {
        pos2 = sHourValueToday.indexOf(',', pos1+1);
        //String s = epex.substring(pos1,pos2);

        //debug_printf("EPEX-String:pos1=%d, pos2=%d  :",pos1,pos2);
        //debug_println(s);
        //debug_printf("EPEX-String %d: %s\r\n",i, s.c_str());
        float fprice =  sHourValueToday.substring(pos1,pos2).toFloat(); 
        //debug_printf("Epex-Raw  hour:%d:  price: %f\r\n",i,fprice);
        float fpriceUser = calcUserkWhPrice(fprice);
        //fprice =  ((fprice / 10.0) + fprice*0.019) + 17.51;
        unsorted_userhour_price[i] = int16_t(fpriceUser*10); // wegen Rundungsfehler *10!
        pos1 = pos2+1;
      }
    }
 }
 return true;
}
*/


String SmartGrid::getWebHourValueString(bool next)
{
 
  if (next)
  {

    return sHourValueNext;
  }
  else
  {
    return sHourValueToday;
  }
  
 }



String SmartGrid::getWebDate(bool next)
{
  if (next)
  {
    return  sDateNext;
  }
  else
  {
    return sDateToday;
  }
}

float SmartGrid::getUserkWhPrice(uint8_t hour)
{
  if (hour < SG_HOURSIZE)
  {
   float f = unsorted_userhour_price[hour] / 10.0;
  //debug_printf("UserkWhPrice_raw: hour,%d, price:%d\r\n",hour, unsorted_epexhour_price[hour]);
  //debug_printf("UserkWhPrice*10 : hour,%f, price:%f\r\n",hour, f);
   return f;
  }
  else
  {
    return 0;
  }
}

static uint8_t looptemp_hour = 99;
static uint8_t looptemp_min  = 99;
/// @brief runs in main loop
/// @param time_now 
void SmartGrid::loop(time_t* time_now)
{
  bool updateWebData    = false;
  bool updateCost       = false;
  bool updateRuleOutput = false;


    _looptime_now_tm = localtime(time_now);
    
    /// Test Update Rule jede Minute
    #define TEST_UPDATE_MIN

    if ((_looptime_now_tm->tm_min != looptemp_min) && (_looptime_now_tm->tm_sec >= 1))
    {
      looptemp_min = _looptime_now_tm->tm_min;
     
       debug_println("---------- SmartGrid::loop minute --------------------");
#ifdef TEST_UPDATE_MIN
      updateRuleOutput = true;
#endif      
    }

    if ((_looptime_now_tm->tm_hour != looptemp_hour) && (_looptime_now_tm->tm_min >= 1))
    {
      debug_println("---------- SmartGrid::loop hourly --------------------");
      looptemp_hour = _looptime_now_tm->tm_hour;
#ifndef TEST_UPDATE_MIN 
      updateRuleOutput = true;
#endif
      if (_looptime_now_tm->tm_hour == 15)
      {
         debug_println("-----------SmartGrid::loop 15:01-----------------------");
        _initUpdate    = true;
        updateWebData = true;
      }
      if (_looptime_now_tm->tm_hour == 00)
      {
        debug_println("-----------SmartGrid::loop Midnight 00:01-----------------------");
        updateWebData = true;
        #ifdef CALC_HOUR_ENERGYPRICE
        updateCost = true;   
        #endif
      }
    }


  /*  --- alt ----
     // get new EPEX-Data at 15:01
    if ((_looptime_now_tm->tm_hour == 15) && (_looptime_now_tm->tm_hour != looptemp_hour))
    { 
       debug_println("-----------SmartGrid::loop 15:01-----------------------");
      _initUpdate    = true;
      _updateWebData = true;
      delay(2000);
      //return;
    }

    // get next EPEX-Data at midnight
    if ((_looptime_now_tm->tm_hour == 00) && (_looptime_now_tm->tm_min==01) && (_looptime_now_tm->tm_sec < 5))
    {
       debug_println("-----------SmartGrid::loop Midnight 00:01-----------------------");
      _updateWebData = true;
      
  #ifdef CALC_HOUR_ENERGYPRICE
      _updateCost = true;   
      //updateCost_monthday(_looptime_now_tm->tm_mday); 
      //updateCost_month(_looptime_now_tm->tm_mon);
  #endif
      delay(2000);
      //return;
    }

    // every hour;
    // switch SG-ready relay
    if (
       //(_looptime_now_tm->tm_min==00) && 
       (_looptime_now_tm->tm_sec < 5)
      )
    {
      debug_println("---------- SmartGrid::loop hourly --------------------");
      if (bRule_OFF[0])
      {
        AsyncWebLog.println("[SGready] Rule_OFF SG1");
      }
       if (bRule_OFF[1])
      {
        AsyncWebLog.println("[SGready]Rule_OFF SG2 **");
      }

      _updateRuleOutput = true;
           
      delay(2000);
    }
    */

    
    if (_initUpdate)
    {
      _initUpdate = false;

      updateCost = true;
      updateRuleOutput = true;
      updateWebData = true;
    }
    
    // --------------------------------------------
    if (updateWebData)
    {
      updateWebData = false;
      debug_println("------ _updateWebData ------");
      bool updateOK = downloadWebData(time_now,false); // akt. day

      // Test zunächst nur akt. day !!!
      //downloadWebData(time_now, true); // day-ahead hat nicht immer daten !!!
      
      if (updateOK == false) // return false from donloadWEbData !
      {
        debug_println("ERROR response from downloadWebData !!");
        delay(800);
      }
    }
    else
    // -------------------------------------------
    if (updateCost)
    {
      debug_println("------ _updateCost --------");
      updateCost = false;
#ifdef CALC_HOUR_ENERGYPRICE
      updateCost_monthday(_looptime_now_tm->tm_mday); 
      updateCost_month(_looptime_now_tm->tm_mon);
  #endif
    }
    
    // --------------------------------------------
    if (updateRuleOutput )
    {
      debug_println("------ _updateRuleOutput ------");
      updateRuleOutput = false;
      getAppRules(); //aus Config.txt daten auswerten und parameter setzten
      if (bRule_OFF[0] == false)
      {
       setAppOutputFromRules(0,_looptime_now_tm->tm_hour);
      }
      else
      {
         AsyncWebLog.printf("[SGready] SG01 Rule_OFF \r\n");
      }

      if (bRule_OFF[1] == false)
      {
       setAppOutputFromRules(1,_looptime_now_tm->tm_hour);
      }
      else
      {
        AsyncWebLog.printf("[SGready] SG02 Rule_OFF\r\n");
      }

    }
}

/// @privatesection private members

void SmartGrid::GetSortedIndices(int16_t numbers[], int16_t indices[], uint16_t size)
{
  u16_t i , j;
  for ( i = 0 ; i < size ; i++ )
  {
    for (j = i; (j>0) && (numbers[ indices [j-1] ] > numbers [i]) ; j-- )
    {
      indices [ j ] = indices [ j - 1 ];
    }
    indices [ j ] = i;
  }
}

void SmartGrid::GetSortedIndices2(int16_t numbers[], int16_t indices[], uint16_t begin, uint16_t end)
{
  int16_t tmp[SG_HOURSIZE];
  uint16_t j =0;

  for (uint16_t i = begin; i <= end; i++)
  {
    tmp[j] = numbers[i];
  
    j++;
  }
  debug_printf("unsort begin:%d - end:%d :    ", begin, end);
  //printArray(tmp, (end-begin)+1);
  GetSortedIndices(tmp, indices, (end - begin)+1);
  for (uint16_t i = 0; i <= ((end - begin)); i++)
  {
    indices[i] = indices[i]  + begin;
  }
}











