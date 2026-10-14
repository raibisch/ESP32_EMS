Hier ist die Erweiterung für deinen ESP32-Code. Um Einstellungen an deinem SG6.0RT zu ändern (wie das Drosseln der Leistung), 
nutzt man Halteregister (Holding Registers) mit dem Funktionscode 0x06 (Write Single Register) oder 0x10 (Write Multiple Registers).


Die Registerbelegungen für Modbus-RTU (über den physischen RS485-Anschluss) und Modbus-TCP (über das WiNet-S Modul) sind beim Sungrow SG6.0RT identisch. Es gibt keine unterschiedlichen Registertabellen für die Protokolle, da das WiNet-S Modul die TCP-Anfragen intern einfach auf das serielle Protokoll des Wechselrichters übersetzt. [1] (/goto?url=CAESawHrOzAV9N5P3JCAslwYxj4MPIAb3erXWM13erAjP-O6pODOqp_7YGx88iVuKMmLHZ8kCsVSzUCczTkT_XKUlc24HF7kbdwgMTEpaOEaLBlP1chDSqRCbF0ZI0xSiO8hntIRt-M_8VZgaVCT), [2] (/goto?url=CAES3wEB6zswFVydnctwPE3-Cgayvi6cD3fwKf47xk1W8iEagzh1_XdaIiHtNQivn_QfalICnTp2g4Q_hZ4HmdPVMn0KfLeh0S-igokvakvFU1AOZjeJDzWdiriehhHaVW3M9VCajRhdyJm2fcG6gMGLAfBhAxCaCqwA40xdm_a5O9eolGXqhlvwTwF7aEff-VZqbrluTvdJtfUoc9709_Yip6JCAhHWthzCLYG3wGNyPCrmnuc2HOyRSOPuWyznUPsdhKagllxnImtZtYupnlnUwu1Eoxa64teMwwLvYnwf-SVZ)
Es gibt jedoch ein paar wichtige Systemregeln, die für die korrekte Programmierung Ihres ESP32 essenziell sind, gefolgt von den wichtigsten Registern für Ihre Anwendung.
Wichtige Systemregeln für Sungrow Modbus

1. Das Adress-Mapping (0-basiert vs. 1-basiert): Sungrow nutzt im offiziellen Handbuch 1-basierte Adressen. In C/C++ Bibliotheken (wie der von Ihnen verwendeten) müssen Sie immer 1 von der Registernummer abziehen. (Beispiel: Register 5008 im Handbuch wird im Code als 5007 abgefragt). [1] (/goto?url=CAEStwEB6zswFalPBh-esG2_6FzQlem3mQkqw3BeYWjOizSKrElj9AMpmXXa7-Gjw9103kGx_p5IZ0ba7gG8ZRSe4u0DCpX5HbYXyzauYLh-BxqwrAg-UVOU9vdDCUQQ99x_PxwMc4TQ9o1RD3h08p3MN2gvzvsgeXi_Mm1BB0nz0zZpdq6rgBVa_Ng2RoU_c5pylXCZBpaTWgj2r11URIAJARKL9W6wWWXcMAV43wk_0uet0q--o_8OiT4), [2] (/goto?url=CAESiwEB6zswFYe_-7Np4R5ppxuou7pX_QBs1Hm9TXEphheumcOE-gSDMdVuR6AyTUwm7AzHHWVnM4xQnnZGZgUJ9rI8ONUMtGdLbFxAKC796F618VrZGGYeEn9vkbBz6VMuqLI3tTvCHy-ICT5rHfq4_-K_VWEReZubcv5vYBR8_4I35G_rfUqHrn_ISoTh), [3] (/goto?url=CAESZwHrOzAVCOgbgbhqCX5fXn3VkZsDF43W2d4m5lZTXTZgsCg0ILZxh4Des1ZsI2sGjg7CWqGPSSlczA4sM0-mRmKTYLYJs5InDRqA2XWcazOXFbJT4RMvdxZq_bnqSmpNAqaxv4HuFMY)

2. Datenformate & Endianness:
	• U16 / S16: Benötigt 1 Register (16-Bit).
	• U32 / S32: Benötigt 2 aufeinanderfolgende Register (32-Bit). Sungrow nutzt bei 32-Bit-Werten das Little-Endian-Format für die Register-Reihenfolge (das niederwertige Wort kommt zuerst), aber Big-Endian innerhalb der Bytes. Wenn Sie 32-Bit Werte auslesen, müssen Sie die beiden empfangenen 16-Bit-Werte im ESP32 korrekt zusammensetzen: (reg2 << 16) | reg1. [1] (/goto?url=CAESlQEB6zswFTiLesVzqYKJRgFSal3dbiqeghC08NC1i3YWGzPiaukO0MmkGqYb-5EyIBOqTaseKX-CnRYjyfGueHe5jhAia8wgQwNxckYsYfEOaJpPuFbvymWsQUE1q5L9sNOT2FBmylxibberUmEIOGYJnos4GLuaGWdn3T6VlSle6r_LnYOOCVXh6Hz1Mo1UXEsoJtSMgw), [2] (/goto?url=CAESawHrOzAV9N5P3JCAslwYxj4MPIAb3erXWM13erAjP-O6pODOqp_7YGx88iVuKMmLHZ8kCsVSzUCczTkT_XKUlc24HF7kbdwgMTEpaOEaLBlP1chDSqRCbF0ZI0xSiO8hntIRt-M_8VZgaVCT), [3] (/goto?url=CAESiwEB6zswFYe_-7Np4R5ppxuou7pX_QBs1Hm9TXEphheumcOE-gSDMdVuR6AyTUwm7AzHHWVnM4xQnnZGZgUJ9rI8ONUMtGdLbFxAKC796F618VrZGGYeEn9vkbBz6VMuqLI3tTvCHy-ICT5rHfq4_-K_VWEReZubcv5vYBR8_4I35G_rfUqHrn_ISoTh)

3. Funktionscodes:
	• Input Register (Read-Only): Werden mit Funktionscode 0x04 abgefragt.
	• Holding Register (Read/Write): Werden mit Funktionscode 0x03 (Lesen) sowie 0x06 oder 0x10 (Schreiben) angesteuert. [1] (/goto?url=CAESiwEB6zswFYe_-7Np4R5ppxuou7pX_QBs1Hm9TXEphheumcOE-gSDMdVuR6AyTUwm7AzHHWVnM4xQnnZGZgUJ9rI8ONUMtGdLbFxAKC796F618VrZGGYeEn9vkbBz6VMuqLI3tTvCHy-ICT5rHfq4_-K_VWEReZubcv5vYBR8_4I35G_rfUqHrn_ISoTh), [2] (/goto?url=CAESlQEB6zswFTiLesVzqYKJRgFSal3dbiqeghC08NC1i3YWGzPiaukO0MmkGqYb-5EyIBOqTaseKX-CnRYjyfGueHe5jhAia8wgQwNxckYsYfEOaJpPuFbvymWsQUE1q5L9sNOT2FBmylxibberUmEIOGYJnos4GLuaGWdn3T6VlSle6r_LnYOOCVXh6Hz1Mo1UXEsoJtSMgw)
  
  1. Wichtige Live-Daten (Input Register – Funktionscode 0x04)
Diese Werte nutzen Sie, um den aktuellen Status des Wechselrichters zu überwachen.
Register (Handbuch)	Adresse (ESP32-Code)	Datentyp	Faktor / Einheit	Beschreibung
5000	4999	U16	–	Gerätestatus (0 = Run, 1 = Stop, 2 = Standby, 9 = Fault)
5008	5007	U32	1 W	Aktuelle Wirkleistung Erzeugung (Gesamt-PV-Leistung AC)
5011	5010	U16	0.1 Hz	Netzfrequenz (z. B. 500 = 50.0 Hz)
5012	5011	U16	0.1 V	Netzspannung Phase A (L1)
5013	5012	U16	0.1 V	Netzspannung Phase B (L2)
5014	5013	U16	0.1 V	Netzspannung Phase C (L3)
5017	5016	U16	0.1 A	Netzstrom Phase A (L1)
5018	5017	U16	0.1 A	Netzstrom Phase B (L2)
5019	5018	U16	0.1 A	Netzstrom Phase C (L3)
5032	5031	U32	1 kWh	Gesamte Energieausbeute (Gesamte Erzeugung seit Installation)
5036	5035	U16	0.1 °C	Interne Temperatur des Wechselrichters
   
   1. Parameter für die Leistungsregelung (Holding Register – Funktionscode 0x03 / 0x10)
Diese Register sind für Ihre dynamische 60%-Regelung entscheidend.
Register (Handbuch)	Adresse (ESP32-Code)	Datentyp	Wertebereich / Skalierung	Beschreibung
13049	13048	U16	0 – 1100 (1 = 0.1 %)	Wirkleistungsbegrenzung (Festwert)
Beispiel: 1000 = 100.0 % Leistung, 600 = 60.0 % Leistung.
13050	13049	U16	0 oder 1	Wirkleistungsbegrenzung aktivieren
0: Deaktiviert (unbegrenzt)
1: Aktiviert (Wechselrichter regelt auf Wert aus 13049).
Hinweis zum Ablauf: Um die Leistungsregelung über den ESP32 zu starten, müssen Sie das Register 13050 einmalig (oder zyklisch zur Sicherheit) auf 1 setzen. Danach schreiben Sie fortlaufend Ihr berechnetes Limit in das Register 13049. [1] (/goto?url=CAESiwEB6zswFYe_-7Np4R5ppxuou7pX_QBs1Hm9TXEphheumcOE-gSDMdVuR6AyTUwm7AzHHWVnM4xQnnZGZgUJ9rI8ONUMtGdLbFxAKC796F618VrZGGYeEn9vkbBz6VMuqLI3tTvCHy-ICT5rHfq4_-K_VWEReZubcv5vYBR8_4I35G_rfUqHrn_ISoTh)
1. Sungrow Smart Meter Daten (Input Register – Funktionscode 0x04)
Nur relevant, falls Sie zukünftig doch ein physikalisches Sungrow Smart Meter (DTSU666) direkt am Wechselrichter anschließen. In diesem Fall liest der Wechselrichter die Zählerdaten selbst ein und stellt sie auf folgenden Registern bereit:
Register (Handbuch)	Adresse (ESP32-Code)	Datentyp	Faktor / Einheit	Beschreibung
5600	5599	S32	1 W	Aktuelle Leistung am Zähler
Positive Werte = Netzbezug
Negative Werte = Netzeinspeisung.
5602	5601	S32	1 W	Leistung Phase A (L1)
5604`	5603	S32	1 W	Leistung Phase B (L2)
5606	5605	S32	1 W	Leistung Phase C (L3)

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