
#ifdef FS_LITTLEFS
 #include <FS.h>
 #include <LittleFS.h>
 #define myFS LittleFS
#else

#ifdef ESP32
 #include <SPIFFS.h>
#endif
 #define myFS SPIFFS
#endif 


