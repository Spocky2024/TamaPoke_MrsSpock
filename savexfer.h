#pragma once
#include <Arduino.h>

// seit 7.11: Speicherstand ueber USB sichern und zurueckspielen. Gegenstueck ist der Web-Installer (Abschnitt "Back up and restore your save").
// Befehle (je eine Zeile mit \n, 115200 Baud, gleiche Technik wie PUT/LS in sdmon.cpp):
//   SAVEINFO     -> "SAVE 1 <fw>", "I <dex> <gesamt> <art> <ei> <name>", "DONE"            (nur aus dem Arbeitsspeicher, schreibt nichts)
//   SAVEGET      -> Kopfzeile, Infozeile, je gespeichertem Wert "K <schluessel> <typ> <wert>", "END <crc32>"
//   SAVEPUT <n>  -> "OK", dann n Byte in Bloecken zu 2048 (nach jedem Block "#"), danach "DONE" und Neustart oder "ERR <grund> ..."
// Die Sicherung enthaelt den gesamten Inhalt des Spielstand-Speichers (NVS-Namespace "tamapoke"): Pokemon, Pokedex, Medaillen und die Einstellungen
// (Sprache, Optik, Ton, Helligkeit). Die Sprites auf der microSD gehoeren nicht dazu.
struct SaveXferInfo {
  const char *fw;      // FW_VERSION, z.B. "7.11"
  uint16_t dex;        // Pokedex-Eintraege (pet.registeredCount())
  uint16_t dexTotal;   // DEX_COUNT
  int16_t species;     // Art des aktiven Pokemon, -1 = Ei
  const char *name;    // Name der aktiven Art (englisch, wie DEX_TBL), beim Ei "Egg"
  uint32_t nowEpoch;   // RTC jetzt, 0 = keine gueltige Uhr
};

// true, wenn die Zeile ein SAVE-Befehl war (dann ist er schon behandelt); sonst false und es geschah nichts
bool saveXferCommand(const char *line, const SaveXferInfo &info);
