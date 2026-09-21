#include "SungrowModbus.h"

//----------------------------------------------------public Functions----------------------------------------------------

bool SungrowModbus::init(const char* sIP)
{
  _ipInitok = _ip.fromString(sIP);
  #ifdef WINET_S
   this->setTimeout(500); // for WiNet-S
  #else
   this->setTimeout(100); // for Ethernet
  #endif
  debug_printf("[SUNGR] Modbus-IP: %s\r\n",sIP);
  return _ipInitok;
}

bool SungrowModbus::readInput(MODBUS_INPUT reg, u16_t &val)
{
  if (this->connected() == 0)
  {
    return false;
  }
  
  uint16_t tmp = uint16_t(inputRegisterRead(1, reg));
  
  if ((reg == MODBUS_INPUT::IN_PWR_ACT1) && (tmp > MAX_OUTPUT_POWER)) // for error for weak connections
  {
    return false;
  }
  
  if ((reg == MODBUS_INPUT::IN_ENE_DAY) && (tmp > 1000))
  {
    return false;
  }

  if ((reg == MODBUS_INPUT::IN_ENE_TOTAL) && (tmp > 0xF000))
  {
    return false;
  }

  val = tmp;
  return true;
}

/// @brief  read Modbus Values
void SungrowModbus::readValues()
{
  int error_reg = 0;
  if (!readInput(MODBUS_INPUT::IN_PWR_ACT1, _power_act1_w)){ error_reg = MODBUS_INPUT::IN_PWR_ACT1;}
  if (!readInput(MODBUS_INPUT::IN_ENE_DAY, _energy_day_kwh10)) { error_reg = MODBUS_INPUT::IN_ENE_DAY;}
  if (!readInput(MODBUS_INPUT::IN_ENE_TOTAL, _energy_total_kwh)) { error_reg = MODBUS_INPUT::IN_ENE_TOTAL;}
  //if (!readInput(MODBUS_INPUT::IN_PWR_ACT2, _power_act2_w)) { error_reg = MODBUS_INPUT::IN_PWR_ACT2;}
 
  if (error_reg != 0)
  {
     debug_printf      ("[SUNGR]<- MBUSERROR! read Reg.:%d!\r\n", error_reg);
     AsyncWebLog.printf("[SUNGR]<- MBUS ERROR! read Reg.:%d!\r\n", error_reg); 
  }
  else
  {
         debug_printf("[SUNGR]<-MBUS %dW Day:%02.1fkWh Sum:%dkWh\r\n", _power_act1_w,  _energy_day_kwh10/10.0, _energy_total_kwh);
   AsyncWebLog.printf("[SUNGR]<-MBUS %dW Day:%02.1fkWh Sum:%dkWh\r\n", _power_act1_w,  _energy_day_kwh10/10.0, _energy_total_kwh);
  }
}

/// @brief  integrate in main loop() with a timer (don't call more than one sec. per loop)
/// @return connected() status
bool SungrowModbus::poll()
{
      
// new 13.6.2026 Ping-Test 
#ifdef ESP32
      if (Ping.ping(_ip,1) > 0)
      {
       debug_printf("[SUNGR] Ping response time : %d/%.2f/%d ms\n", Ping.minTime(), Ping.averageTime(), Ping.maxTime());
       //AsyncWebLog.println("[PING] OK!");
       _ipInitok = true;
      } 
      else 
      {
       debug_println("[SUNGR] ERROR! no Ping");
       AsyncWebLog.println("[SUNGR] ERROR! no Ping");
       delay(200);
       _ipInitok = false;
      }
#endif
       

  if (!connected() ) 
  {
    if (!_ipInitok)
    {
      debug_println("[SUNGROW] ERROR at init)");
      return false;
    }
    // client not connected: start the Modbus TCP client
    debug_println("[SUNGROW] try to connect to Modbus TCP server");

    if (!this->begin(_ip))
    {
      debug_println     ("[SUNGROW] ERROR TCP connect");
      AsyncWebLog.printf("[SUNG] ERROR TCP connect\r\n");
      delay(200);
    
    } else {
      debug_println("[SUNGROW] Modbus TCP Client connected");
    }
  }
  else
  {
    readValues();
  }
  return connected();
}




