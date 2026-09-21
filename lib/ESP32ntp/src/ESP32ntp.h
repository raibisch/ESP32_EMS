#pragma once 

#include <Arduino.h>
#include <time.h>
#ifdef ESP32
#include <esp_sntp.h>
#else
#include <sys/time.h>                   // struct timeval
#endif


/*
Die Bibliothek stellt verschiedenste Funktionen zum Abfragen und Manipulieren von Zeit und Datumswerten zur Verfügung.
*/


class ESP32ntp
{
  private:
    struct tm timeinfo;
    time_t now;
    time_t unixTime = 0;

 public: 
    ESP32ntp(){};
   ~ESP32ntp() {};
    bool begin(const char* timezone, const char* ntpserver1, const char* ntpserver2 = NULL);
    char* getTimeString();
    char* getDateString();
    int getWeekday();
    bool update(); 
    time_t getUnixTime();
    struct tm* getTimeInfo();
};
