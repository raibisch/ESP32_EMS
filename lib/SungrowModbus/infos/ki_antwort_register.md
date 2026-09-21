Hier ist die Erweiterung für deinen ESP32-Code. Um Einstellungen an deinem SG6.0RT zu ändern (wie das Drosseln der Leistung), 
nutzt man Halteregister (Holding Registers) mit dem Funktionscode 0x06 (Write Single Register) oder 0x10 (Write Multiple Registers).

## Code-Erweiterung für die Leistungsbegrenzung

Füge diese Funktion in deinen bestehenden ESP32-Sketch ein. Sie führt zwei Schritte aus, die von der Sungrow-Firmware zwingend vorgeschrieben sind:

   1. Aktivierung: Schreibt 0xAA (Aktivieren) in das Register 5200.
   2. Limit setzen: Schreibt den Prozentwert in das Register 5201 (Skalierung: 0,1 %, d. h. 500 entspricht 50,0 %).

Hinweis: Da die Bibliothek 0-basiert arbeitet, ziehen wir im Code wieder 1 von den Registernummern ab (5199 und 5200).

``` c++
// Funktion zum Setzen des Leistungslimits in Prozent (z.B. 50 für 50%)
// ====================================================================
void setInverterPowerLimit(uint16_t limitPercent) 
{  
  // Sicherstellen, dass das Limit im erlaubten Bereich liegt (0 bis 100%)
  if (limitPercent > 100) limitPercent = 100;
  
  // Sungrow erwartet den Wert mit dem Faktor 10 (z.B. 50% -> 500)
  uint16_t registerValue = limitPercent * 10;
  uint8_t result;

  // 1. Schritt: Wirkleistungsregelung im Inverter aktivieren
  // Register 5200 (0-basiert = 5199). Wert 0x00AA (dezimal 170) = Aktiviert
  result = node.writeSingleRegister(5199, 170);
  
  if (result == node.ku8MBSuccess) {
    Serial.println("Wirkleistungsregelung erfolgreich aktiviert.");
  } else {
    Serial.print("Fehler beim Aktivieren der Regelung: 0x");
    Serial.println(result, HEX);
    return; // Abbrechen, wenn der erste Schritt fehlschlägt
  }

  // Kurz warten, damit der Inverter den Befehl verarbeiten kann
  delay(100);

  // 2. Schritt: Limit in Prozent schreiben
  // Register 5201 (0-basiert = 5200)
  result = node.writeSingleRegister(5200, registerValue);

  if (result == node.ku8MBSuccess) {
    Serial.print("Leistungslimit erfolgreich gesetzt auf: ");
    Serial.print(limitPercent);
    Serial.println("%");
  } else {
    Serial.print("Fehler beim Setzen des Limits: 0x");
    Serial.println(result, HEX);
  }
}
```

## Wie du die Funktion im loop() aufrufst

Du kannst die Funktion jetzt an jeder beliebigen Stelle in deinem Code triggern – zum Beispiel, wenn deine Smart-Home-Logik (oder ein angeschlossener Stromzähler) erkennt, dass zu viel Strom ins Netz eingespeist wird:

``` c++
void loop() {
  // ... (Hier steht dein bestehender Code zur Verbindung und zum Auslesen) ...

  // Beispiel: Inverter auf 70% drosseln (beim SG6.0RT entspricht das max. 4.2 kW)
  static bool limitBereitsGesetzt = false;
  
  if (!limitBereitsGesetzt && wifiClient.connected()) {
    setInverterPowerLimit(70); 
    limitBereitsGesetzt = true; // Nur einmalig ausführen
  }

  delay(5000);
}
```

## Wichtiger Hinweis zum Flash-Speicher

Sungrow-Inverter speichern diese per Modbus gesendeten Konfigurationswerte im EEPROM/Flash-Speicher. Schicke diesen Schreibbefehl daher nicht in jeder Sekunde im Dauerloop ab, sondern nur dann, wenn sich der gewünschte Wert tatsächlich geändert hat. Zu häufige Schreibzyklen (viele Tausende Male am Tag) können den internen Speicher des Inverters vorzeitig abnutzen.
Möchtest du zusätzlich sehen, wie man die Regelung wieder komplett abschaltet, um den Inverter wieder auf 100 % freizugeben?

``` c++
// Funktion zum vollständigen Aufheben aller Leistungslimits
void resetInverterPowerLimit() {
  uint8_t result;

  // Register 5200 (0-basiert = 5199). 
  // Wert 0x0055 (dezimal 85) = Wirkleistungsregelung komplett deaktivieren (Full Open)
  result = node.writeSingleRegister(5199, 85);
  
  if (result == node.ku8MBSuccess) {
    Serial.println("Leistungslimit erfolgreich aufgehoben. Inverter läuft wieder mit 100%.");
  } else {
    Serial.print("Fehler beim Aufheben des Limits: 0x");
    Serial.println(result, HEX);
  }
}


```