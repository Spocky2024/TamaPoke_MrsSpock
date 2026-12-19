// savexfer.cpp -- seit 7.11: Speicherstand ueber USB sichern und zurueckspielen (Befehle und Zeilenformat siehe savexfer.h)
//
// Der Spielstand liegt im NVS-Namespace "tamapoke". SX_TBL listet GENAU die Schluessel, die das Spiel dort ablegt (Pet::save() in pet.cpp, dazu die
// Einstellungen in TamaPoke.ino / audio.cpp / i18n.cpp), mit genau dem Typ, mit dem sie geschrieben werden (ein anderer Typ wuerde beim Laden den
// Standardwert liefern). Gelesen und geschrieben wird nur ueber die normale Preferences-Schnittstelle.
// WICHTIG fuer kuenftige Versionen: Kommt im Spiel ein NVS-Schluessel dazu, gehoert er hier in die Tabelle (precheck_711.py vergleicht Tabelle und
// Quelltext in beide Richtungen). Aeltere Sicherungen bleiben einspielbar: Schluessel, die in der Sicherung fehlen, werden auf dem Geraet entfernt,
// das Spiel nimmt beim Laden dann seine Standardwerte.
//
// Zurueckspielen (SAVEPUT) in vier Schritten; die ersten beiden koennen abbrechen, ohne den Spielstand zu veraendern:
//   1. Empfangen und PRUEFEN: Pruefsumme, Format, Version (keine Sicherung einer NEUEREN Firmware), jeder Schluessel, Typ und Wert. Bis hierhin wird
//      nichts geschrieben.
//   2. Kein Nachholen von Zeit: Die Zeitstempel der Sicherung werden auf "jetzt" verschoben (sxRebase), sonst wuerde der naechste Start die Zeit seit der
//      Sicherung nachrechnen und jedes Pokemon waere weggelaufen.
//   3. Schreiben (init=0 zuerst, init=1 zuletzt), danach alles zum Gegenpruefen zurueck lesen. Bei einem Fehler wird der vorherige Stand wieder
//      hergestellt. Faellt der Strom mitten im Schreiben aus, bleibt init=0: das Spiel beginnt dann mit einem neuen Ei statt mit einer Mischung aus
//      altem und neuem Stand, und die Sicherung kann einfach noch einmal eingespielt werden.
//   4. DONE melden und neu starten. Danach KEIN pet.save(): der Arbeitsspeicher haelt noch den alten Stand.
#include "savexfer.h"
#include <Preferences.h>
#include "pet.h"

#define SX_FORMAT 1
#define SX_MAX_BYTES 32768UL      // groesste angenommene Sicherung (ein voller Spielstand ist ca. 12 KB gross)
#define SX_LINE_MAX 2400          // laengste Zeile (dexenc & Co.: 988 Byte = 1976 Hexzeichen)
#define SX_TX_TIMEOUT_MS 1000     // waehrend der Ausgabe darf Serial blockieren; setup() stellt sonst setTxTimeoutMs(0) ein und Bytes gingen verloren
#define SX_TX_TIMEOUT_IDLE 0      // Zustand aus setup() (TamaPoke.ino), wird nach jeder Ausgabe wieder eingestellt

enum : uint8_t { SXT_U8, SXT_BOOL, SXT_U16, SXT_I16, SXT_U32, SXT_BYTES, SXT_STR };
// SXF_TIME: Zeitstempel (Sekunden), der um den Abstand "jetzt - Sicherung" verschoben wird; SXF_DAY: Tagesnummer (Sekunden / 86400), um die Tage verschoben;
// SXF_SEEN: der Zeitpunkt der letzten Speicherung selbst ("seen"), wird auf "jetzt" gesetzt
enum : uint8_t { SXF_TIME = 1, SXF_DAY = 2, SXF_SEEN = 4 };
struct SxKey { const char *key; uint8_t type; uint16_t size; uint8_t flags; };   // size: Bytes bei "bytes", groesste Zeichenzahl bei "str", sonst 0
static const char *const SX_TNAME[] = { "u8", "bool", "u16", "i16", "u32", "bytes", "str" };

// Reihenfolge wie in Pet::save(); danach die Einstellungen. Erzeugt mit gen_table.py aus dem Quelltext (nichts von Hand getippt).
static const SxKey SX_TBL[] = {
  { "full", SXT_U8, 0, 0 },
  { "joy", SXT_U8, 0, 0 },
  { "ene", SXT_U8, 0, 0 },
  { "hyg", SXT_U8, 0, 0 },
  { "poop", SXT_U8, 0, 0 },
  { "wgt", SXT_U8, 0, 0 },
  { "gatk", SXT_U8, 0, 0 },
  { "gdef", SXT_U8, 0, 0 },
  { "gspe", SXT_U8, 0, 0 },
  { "tatk", SXT_U8, 0, 0 },
  { "tdef", SXT_U8, 0, 0 },
  { "tspe", SXT_U8, 0, 0 },
  { "bk", SXT_BOOL, 0, 0 },
  { "blc", SXT_U8, 0, 0 },
  { "shy", SXT_BOOL, 0, 0 },
  { "eshy", SXT_BOOL, 0, 0 },
  { "stpk", SXT_BOOL, 0, 0 },
  { "dexsh", SXT_BYTES, sizeof(Pet::dexShinyReg), 0 },
  { "age", SXT_U32, 0, 0 },
  { "dexn", SXT_I16, 0, 0 },
  { "eggT2", SXT_I16, 0, 0 },
  { "crack", SXT_U8, 0, 0 },
  { "mist", SXT_U8, 0, 0 },
  { "evolate", SXT_U8, 0, 0 },
  { "pstrk", SXT_U8, 0, 0 },
  { "lvmist", SXT_U8, 0, 0 },
  { "mistep", SXT_U32, 0, SXF_TIME },
  { "wgreen", SXT_U32, 0, SXF_TIME },
  { "pdcyc", SXT_U32, 0, SXF_TIME },
  { "pdclean", SXT_BOOL, 0, 0 },
  { "pdwassl", SXT_BOOL, 0, 0 },
  { "finalep", SXT_U32, 0, SXF_TIME },
  { "tripflag", SXT_BOOL, 0, 0 },
  { "hatchep", SXT_U32, 0, SXF_TIME },
  { "wkday", SXT_U8, 0, 0 },
  { "wkdayd", SXT_U32, 0, 0 },
  { "achvcnt", SXT_U8, 0, 0 },
  { "achvk", SXT_BYTES, sizeof(Pet::achvKind), 0 },
  { "achvv", SXT_BYTES, sizeof(Pet::achvValue), 0 },
  { "bigtrip", SXT_BOOL, 0, 0 },
  { "rndzvs2", SXT_BOOL, 0, 0 },
  { "sleep", SXT_BOOL, 0, 0 },
  { "lout", SXT_BOOL, 0, 0 },
  { "lend", SXT_U8, 0, 0 },
  { "seen", SXT_U32, 0, SXF_SEEN },
  { "napcd", SXT_U32, 0, SXF_TIME },
  { "bathcd", SXT_U32, 0, SXF_TIME },
  { "carecd", SXT_U32, 0, SXF_TIME },
  { "berrycd", SXT_U32, 0, SXF_TIME },
  { "fardec1", SXT_BOOL, 0, 0 },
  { "glit", SXT_BOOL, 0, 0 },
  { "glfight", SXT_U8, 0, 0 },
  { "bage", SXT_U16, 0, 0 },
  { "rdyage", SXT_U32, 0, 0 },
  { "evodec", SXT_U8, 0, 0 },
  { "evodec1", SXT_BOOL, 0, 0 },
  { "pslot", SXT_U8, 0, 0 },
  { "pday", SXT_U32, 0, 0 },
  { "dexreg", SXT_BYTES, sizeof(Pet::dexReg), 0 },
  { "dexmed", SXT_BYTES, sizeof(Pet::dexMedals), 0 },
  { "dexenc", SXT_BYTES, sizeof(Pet::dexEncounters), 0 },
  { "dexbtl", SXT_BYTES, sizeof(Pet::dexBattleTotal), 0 },
  { "dexbtw", SXT_BYTES, sizeof(Pet::dexBattleWins), 0 },
  { "dexrai", SXT_BYTES, sizeof(Pet::dexRaised), 0 },
  { "totsteps", SXT_U32, 0, 0 },
  { "daysteps", SXT_U32, 0, 0 },
  { "daystepd", SXT_U32, 0, 0 },
  { "mberry", SXT_U16, 0, 0 },
  { "strk", SXT_U16, 0, 0 },
  { "bstrk", SXT_U16, 0, 0 },
  { "cday", SXT_U32, 0, SXF_DAY },
  { "relday", SXT_U32, 0, 0 },
  { "relcd", SXT_U32, 0, 0 },
  { "favs", SXT_BYTES, sizeof(Pet::favorites), 0 },
  { "favmiss", SXT_U8, 0, 0 },
  { "pdtier", SXT_U8, 0, 0 },
  { "bond", SXT_U8, 0, 0 },
  { "lifeatk", SXT_U8, 0, 0 },
  { "lifedef", SXT_U8, 0, 0 },
  { "lifespe", SXT_U8, 0, 0 },
  { "stepshatch", SXT_U32, 0, 0 },
  { "winstreak", SXT_U8, 0, 0 },
  { "soloend", SXT_U32, 0, SXF_TIME },
  { "solocnt", SXT_U8, 0, 0 },
  { "soloday", SXT_U32, 0, 0 },
  { "solodend", SXT_U32, 0, 0 },
  { "soloev1", SXT_BOOL, 0, 0 },
  { "soloev5", SXT_BOOL, 0, 0 },
  { "soloev6", SXT_BOOL, 0, 0 },
  { "bondtoday", SXT_U8, 0, 0 },
  { "negl", SXT_U8, 0, 0 },
  { "bondhr", SXT_U32, 0, 0 },
  { "medal", SXT_U16, 0, 0 },
  { "tmedal", SXT_U16, 0, 0 },
  { "ghi", SXT_U16, 0, 0 },
  { "pkdef", SXT_U16, 0, 0 },
  { "traincnt", SXT_U8, 0, 0 },
  { "battlecnt", SXT_U8, 0, 0 },
  { "gamecnt", SXT_U8, 0, 0 },
  { "nick", SXT_STR, sizeof(Pet::nick) - 1, 0 },
  { "brightn", SXT_U8, 0, 0 },
  { "look", SXT_U8, 0, 0 },
  { "snd", SXT_BOOL, 0, 0 },
  { "lang", SXT_U8, 0, 0 },
};
#define SX_N (sizeof(SX_TBL) / sizeof(SX_TBL[0]))
#define SX_STR_CAP (sizeof(Pet::nick))   // Puffer fuer "str" inklusive Endnull

// Fehlercodes des Pruefens (sxParse)
enum { SXE_OK = 0, SXE_FORMAT, SXE_CRC, SXE_NEWER, SXE_KEY, SXE_TYPE, SXE_VALUE, SXE_DUP, SXE_MISSING };

// ---------------------------------------------------------------------------------------------------------------------------------------------------
// Pruefsumme und kleine Helfer
// ---------------------------------------------------------------------------------------------------------------------------------------------------

// CRC-32 (IEEE 802.3, wie zlib/PNG). c ist der laufende Wert OHNE Vor-/Nachbearbeitung: Start 0xFFFFFFFF, Ergebnis = ~c
static uint32_t sxCrc(uint32_t c, const uint8_t *d, size_t n) {
  for (size_t i = 0; i < n; i++) {
    c ^= d[i];
    for (int k = 0; k < 8; k++) c = (c >> 1) ^ (0xEDB88320UL & (0UL - (c & 1UL)));
  }
  return c;
}

static int sxHex(char c) {   // nur Kleinbuchstaben: es gibt genau eine Schreibweise
  if (c >= '0' && c <= '9') return c - '0';
  if (c >= 'a' && c <= 'f') return c - 'a' + 10;
  return -1;
}

// "7.11" -> 7011 (Hauptzahl * 1000 + Nebenzahl), -1 = ungueltig
static int32_t sxVer(const char *s) {
  int a = 0, b = 0, na = 0, nb = 0;
  while (*s >= '0' && *s <= '9' && na < 3) { a = a * 10 + (*s++ - '0'); na++; }
  if (!na || *s++ != '.') return -1;
  while (*s >= '0' && *s <= '9' && nb < 3) { b = b * 10 + (*s++ - '0'); nb++; }
  if (!nb || *s) return -1;
  return a * 1000 + b;
}

// strikt dezimal: keine fuehrenden Nullen, kein '+', kein "-0", hoechstens 10 Stellen
static bool sxDec(const char *s, bool allowNeg, int64_t lo, int64_t hi, int64_t *out) {
  bool neg = false;
  if (*s == '-') { if (!allowNeg) return false; neg = true; s++; }
  if (!*s) return false;
  if (s[0] == '0' && (s[1] || neg)) return false;
  int64_t v = 0;
  int nd = 0;
  for (; *s; s++) {
    if (*s < '0' || *s > '9') return false;
    v = v * 10 + (*s - '0');
    if (++nd > 10) return false;
  }
  if (neg) v = -v;
  if (v < lo || v > hi) return false;
  *out = v;
  return true;
}

static uint16_t sxCap(const SxKey &k) {   // Platz im Bild je Schluessel
  switch (k.type) {
    case SXT_U8: case SXT_BOOL: return 1;
    case SXT_U16: case SXT_I16: return 2;
    case SXT_U32: return 4;
    case SXT_STR: return (uint16_t)(k.size + 1);
    default: return k.size;
  }
}

static size_t sxStrLen(const char *s, size_t max) {   // wie strnlen
  size_t n = 0;
  while (n < max && s[n]) n++;
  return n;
}

static size_t sxIdx(const char *key) {
  for (size_t i = 0; i < SX_N; i++) if (strcmp(SX_TBL[i].key, key) == 0) return i;
  return SX_N;
}

// Name fuer Fehlermeldungen: nur Buchstaben, Ziffern, '_' (der Schluessel stammt aus einer Datei)
static void sxCopyBad(char *dst, const char *src) {
  size_t j = 0;
  for (; src[j] && j < 15; j++) {
    char c = src[j];
    dst[j] = ((c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9') || c == '_' || c == '.') ? c : '?';
  }
  dst[j] = 0;
}

// ---------------------------------------------------------------------------------------------------------------------------------------------------
// Bild: alle Werte der Tabelle im Arbeitsspeicher (aus dem NVS gelesen oder aus einer Sicherung geprueft)
// ---------------------------------------------------------------------------------------------------------------------------------------------------
struct SxImg {
  uint8_t *data;       // alle Werte hintereinander, Platz je Schluessel: sxCap()
  uint16_t off[SX_N];
  uint16_t len[SX_N];  // Laenge des Werts (bei "str" ohne Endnull)
  uint8_t has[SX_N];   // 1 = der Schluessel ist vorhanden
};

static SxImg *imgNew() {
  SxImg *im = (SxImg *)calloc(1, sizeof(SxImg));
  if (!im) return nullptr;
  uint32_t tot = 0;
  for (size_t i = 0; i < SX_N; i++) { im->off[i] = (uint16_t)tot; tot += sxCap(SX_TBL[i]); }
  if (tot > 0xFFFF) { free(im); return nullptr; }
  im->data = (uint8_t *)calloc(1, tot ? tot : 1);
  if (!im->data) { free(im); return nullptr; }
  return im;
}

static void imgFree(SxImg *im) {
  if (!im) return;
  free(im->data);
  free(im);
}

static uint32_t sxGet32(const SxImg *im, size_t i) { uint32_t v; memcpy(&v, im->data + im->off[i], 4); return v; }
static void sxSet32(SxImg *im, size_t i, uint32_t v) { memcpy(im->data + im->off[i], &v, 4); im->len[i] = 4; im->has[i] = 1; }

// NVS -> Bild. false = ein vorhandener Schluessel liess sich nicht in der erwarteten Groesse lesen (*bad = sein Name)
static bool sxReadAll(Preferences &p, SxImg *im, const char **bad) {
  for (size_t i = 0; i < SX_N; i++) {
    const SxKey &k = SX_TBL[i];
    uint8_t *d = im->data + im->off[i];
    im->has[i] = 0;
    im->len[i] = 0;
    if (!p.isKey(k.key)) continue;
    switch (k.type) {
      case SXT_U8:   d[0] = p.getUChar(k.key, 0); im->len[i] = 1; break;
      case SXT_BOOL: d[0] = p.getBool(k.key, false) ? 1 : 0; im->len[i] = 1; break;
      case SXT_U16:  { uint16_t v = p.getUShort(k.key, 0); memcpy(d, &v, 2); im->len[i] = 2; break; }
      case SXT_I16:  { int16_t v = p.getShort(k.key, 0); memcpy(d, &v, 2); im->len[i] = 2; break; }
      case SXT_U32:  { uint32_t v = p.getUInt(k.key, 0); memcpy(d, &v, 4); im->len[i] = 4; break; }
      case SXT_BYTES:
        if (p.getBytes(k.key, d, k.size) != k.size) { *bad = k.key; return false; }
        im->len[i] = k.size;
        break;
      default:  // SXT_STR
        memset(d, 0, SX_STR_CAP);
        p.getString(k.key, (char *)d, SX_STR_CAP);
        im->len[i] = (uint16_t)sxStrLen((const char *)d, k.size);
        break;
    }
    im->has[i] = 1;
  }
  return true;
}

// Bild -> NVS: vorhandene Werte schreiben, fehlende entfernen. false = Schreibfehler (*bad = Name des ersten betroffenen Schluessels).
// keepGoing: beim Rueckweg wird trotz eines Fehlers bis zum Ende weitergemacht (moeglichst viel wiederherstellen)
static bool sxWriteAll(Preferences &p, const SxImg *im, const char **bad, bool keepGoing) {
  bool all = true;
  for (size_t i = 0; i < SX_N; i++) {
    const SxKey &k = SX_TBL[i];
    const uint8_t *d = im->data + im->off[i];
    bool ok = true;
    if (!im->has[i]) {
      if (p.isKey(k.key)) ok = p.remove(k.key);
    } else {
      switch (k.type) {
        case SXT_U8:   ok = (p.putUChar(k.key, d[0]) == 1); break;
        case SXT_BOOL: ok = (p.putBool(k.key, d[0] != 0) == 1); break;
        case SXT_U16:  { uint16_t v; memcpy(&v, d, 2); ok = (p.putUShort(k.key, v) == 2); break; }
        case SXT_I16:  { int16_t v; memcpy(&v, d, 2); ok = (p.putShort(k.key, v) == 2); break; }
        case SXT_U32:  { uint32_t v; memcpy(&v, d, 4); ok = (p.putUInt(k.key, v) == 4); break; }
        case SXT_BYTES: ok = (p.putBytes(k.key, d, k.size) == k.size); break;
        default: {  // SXT_STR (ein leerer Text meldet auch beim Gelingen 0; den faengt das Gegenpruefen ab)
          char t[SX_STR_CAP];
          memcpy(t, d, im->len[i]);
          t[im->len[i]] = 0;
          size_t r = p.putString(k.key, t);
          ok = (im->len[i] == 0) || (r == im->len[i]);
          break;
        }
      }
    }
    if (!ok) {
      if (all) *bad = k.key;   // der erste Fehler wird gemeldet
      all = false;
      if (!keepGoing) return false;
    }
  }
  return all;
}

// zwei Bilder gleich? (Gegenpruefen nach dem Schreiben). *bad = erster abweichender Schluessel
static bool sxSame(const SxImg *a, const SxImg *b, const char **bad) {
  for (size_t i = 0; i < SX_N; i++) {
    if (a->has[i] != b->has[i] || a->len[i] != b->len[i] ||
        memcmp(a->data + a->off[i], b->data + b->off[i], a->len[i]) != 0) { *bad = SX_TBL[i].key; return false; }
  }
  return true;
}

// Kein Nachholen von Zeit: Die Sicherung wird so eingespielt, als waere sie in diesem Moment gemacht worden.
//  - "seen" (Zeitpunkt der letzten Speicherung) wird "jetzt": der naechste Start rechnet keine Minuten nach (kein Altern, keine Pflegefehler, kein Weglaufen)
//  - Zeitstempel, die eine Dauer messen (Wartezeiten, "seit wann"), wandern um denselben Abstand mit: die Restzeit bleibt erhalten und es entsteht
//    keine Medaille nur dadurch, dass die Sicherungsdatei lag
//  - die Tagesnummer der Pflege-Serie wandert um die vergangenen Tage mit: die Serie reisst durch die Wartezeit nicht ab und waechst auch nicht
//  - NICHT verschoben werden Werte, die an den Kalender gebunden sind (Mitternacht, Tageszaehler, Wochentag): sie laufen mit der echten Uhr
//  - Ohne gueltige Uhr (now == 0) wird "seen" entfernt: der naechste Start rechnet dann ebenfalls nichts nach
//  - Hat die Sicherung kein "seen", gibt es keinen Bezugspunkt: nichts wird verschoben, "seen" wird "jetzt"
static void sxRebase(SxImg *im, uint32_t now) {
  size_t si = SX_N;
  for (size_t i = 0; i < SX_N; i++) if (SX_TBL[i].flags & SXF_SEEN) si = i;
  if (si == SX_N) return;
  uint32_t bSeen = (im->has[si] && im->len[si] == 4) ? sxGet32(im, si) : 0;
  if (now == 0) { im->has[si] = 0; im->len[si] = 0; return; }
  if (bSeen) {
    int64_t delta = (int64_t)now - (int64_t)bSeen;
    int64_t dd = (int64_t)(now / 86400UL) - (int64_t)(bSeen / 86400UL);
    for (size_t i = 0; i < SX_N; i++) {
      uint8_t f = SX_TBL[i].flags;
      if (!(f & (SXF_TIME | SXF_DAY)) || !im->has[i] || im->len[i] != 4) continue;
      uint32_t v = sxGet32(im, i);
      if (!v) continue;   // 0 = nicht gesetzt
      int64_t n = (int64_t)v + ((f & SXF_TIME) ? delta : dd);
      if (n < 1) n = 1;
      if (n > 0xFFFFFFFFLL) n = 0xFFFFFFFFLL;
      sxSet32(im, i, (uint32_t)n);
    }
  }
  sxSet32(im, si, now);
}

// ---------------------------------------------------------------------------------------------------------------------------------------------------
// Text -> Bild (SAVEPUT): alles pruefen, bevor irgendetwas geschrieben wird
// ---------------------------------------------------------------------------------------------------------------------------------------------------

// einzelner Wert; d hat Platz fuer sxCap(k)
static bool sxParseVal(const SxKey &k, const char *s, uint8_t *d, uint16_t *len) {
  int64_t v = 0;
  switch (k.type) {
    case SXT_U8:
      if (!sxDec(s, false, 0, 255, &v)) return false;
      d[0] = (uint8_t)v; *len = 1; return true;
    case SXT_BOOL:
      if ((s[0] != '0' && s[0] != '1') || s[1]) return false;
      d[0] = (uint8_t)(s[0] - '0'); *len = 1; return true;
    case SXT_U16: {
      if (!sxDec(s, false, 0, 65535, &v)) return false;
      uint16_t x = (uint16_t)v; memcpy(d, &x, 2); *len = 2; return true;
    }
    case SXT_I16: {
      if (!sxDec(s, true, -32768, 32767, &v)) return false;
      int16_t x = (int16_t)v; memcpy(d, &x, 2); *len = 2; return true;
    }
    case SXT_U32: {
      if (!sxDec(s, false, 0, 4294967295LL, &v)) return false;
      uint32_t x = (uint32_t)v; memcpy(d, &x, 4); *len = 4; return true;
    }
    case SXT_BYTES: {
      size_t L = strlen(s);
      if (L != (size_t)k.size * 2) return false;
      for (size_t j = 0; j < k.size; j++) {
        int h = sxHex(s[2 * j]), l = sxHex(s[2 * j + 1]);
        if (h < 0 || l < 0) return false;
        d[j] = (uint8_t)(h * 16 + l);
      }
      *len = k.size;
      return true;
    }
    default: {  // SXT_STR: Hex, "-" = leer; kein Nullbyte im Text
      if (s[0] == '-' && !s[1]) { d[0] = 0; *len = 0; return true; }
      size_t L = strlen(s);
      if ((L & 1) || L / 2 > k.size) return false;
      for (size_t j = 0; j < L / 2; j++) {
        int h = sxHex(s[2 * j]), l = sxHex(s[2 * j + 1]);
        if (h < 0 || l < 0) return false;
        d[j] = (uint8_t)(h * 16 + l);
        if (d[j] == 0) return false;
      }
      d[L / 2] = 0;
      *len = (uint16_t)(L / 2);
      return true;
    }
  }
}

// Werte, die das Spiel als Index in feste Tabellen benutzt: ausserhalb des Bereichs waere ein Absturz moeglich (nur bei absichtlich verfaelschten Dateien)
static bool sxSane(size_t i, const SxImg *im) {
  const char *k = SX_TBL[i].key;
  const uint8_t *d = im->data + im->off[i];
  if (strcmp(k, "dexn") == 0) { int16_t v; memcpy(&v, d, 2); return v >= -1 && v <= DEX_COUNT; }
  if (strcmp(k, "eggT2") == 0) { int16_t v; memcpy(&v, d, 2); return v >= 0 && v <= DEX_COUNT; }
  if (strcmp(k, "wkday") == 0) return d[0] <= 6;
  if (strcmp(k, "favs") == 0) {
    for (size_t j = 0; j + 1 < im->len[i]; j += 2) { int16_t v; memcpy(&v, d + j, 2); if (v < 0 || v > DEX_COUNT) return false; }
  }
  return true;
}

// t: die ganze Sicherung (n Byte, wird veraendert). Ergebnis SXE_*; bad: bei Schluessel-Fehlern der Name des Schluessels, bei NEWER die Version der Sicherung
static int sxParse(char *t, size_t n, int32_t ownVer, SxImg *im, char *bad) {
  bad[0] = 0;
  // 1. Letzte Zeile "END xxxxxxxx" und Pruefsumme ueber alles davor
  if (n < 14 || t[n - 1] != '\n') return SXE_FORMAT;
  size_t ls = n - 1;
  while (ls > 0 && t[ls - 1] != '\n') ls--;
  if (n - 1 - ls != 12 || memcmp(t + ls, "END ", 4) != 0) return SXE_FORMAT;
  uint32_t want = 0;
  for (int j = 0; j < 8; j++) {
    int h = sxHex(t[ls + 4 + j]);
    if (h < 0) return SXE_FORMAT;
    want = (want << 4) | (uint32_t)h;
  }
  if ((uint32_t)~sxCrc(0xFFFFFFFFUL, (const uint8_t *)t, ls) != want) return SXE_CRC;
  // 2. Zeilen davor: Kopf, Info, dann nur K-Zeilen
  size_t pos = 0;
  int lineNo = 0;
  while (pos < ls) {
    char *l = t + pos;
    char *nl = (char *)memchr(l, '\n', ls - pos);
    if (!nl) return SXE_FORMAT;
    size_t ll = (size_t)(nl - l);
    pos += ll + 1;
    if (ll == 0 || ll > SX_LINE_MAX - 2) return SXE_FORMAT;
    *nl = 0;
    if (lineNo == 0) {                       // SAVE 1 <fw>
      if (ll < 8 || memcmp(l, "SAVE ", 5) != 0 || l[5] != ('0' + SX_FORMAT) || l[6] != ' ') return SXE_FORMAT;
      int32_t v = sxVer(l + 7);
      if (v < 0) return SXE_FORMAT;
      if (v > ownVer) { sxCopyBad(bad, l + 7); return SXE_NEWER; }
    } else if (lineNo == 1) {                // I ...  (nur zur Anzeige)
      if (l[0] != 'I' || l[1] != ' ') return SXE_FORMAT;
    } else {                                 // K <schluessel> <typ> <wert>
      if (l[0] != 'K' || l[1] != ' ') return SXE_FORMAT;
      char *key = l + 2;
      char *ty = strchr(key, ' ');
      if (!ty) return SXE_FORMAT;
      *ty++ = 0;
      char *val = strchr(ty, ' ');
      if (!val) return SXE_FORMAT;
      *val++ = 0;
      if (!*val || strchr(val, ' ')) return SXE_FORMAT;
      sxCopyBad(bad, key);
      size_t i = sxIdx(key);
      if (i == SX_N) return SXE_KEY;
      const SxKey &k = SX_TBL[i];
      if (strcmp(SX_TNAME[k.type], ty) != 0) return SXE_TYPE;
      if (im->has[i]) return SXE_DUP;
      if (!sxParseVal(k, val, im->data + im->off[i], &im->len[i])) return SXE_VALUE;
      im->has[i] = 1;
      if (!sxSane(i, im)) return SXE_VALUE;
    }
    lineNo++;
  }
  if (lineNo < 3) return SXE_FORMAT;
  size_t dn = sxIdx("dexn");   // jeder echte Spielstand enthaelt die aktive Art
  if (dn == SX_N || !im->has[dn]) { sxCopyBad(bad, "dexn"); return SXE_MISSING; }
  bad[0] = 0;
  return SXE_OK;
}

// ---------------------------------------------------------------------------------------------------------------------------------------------------
// Bild -> Text (SAVEGET, SAVEINFO)
// ---------------------------------------------------------------------------------------------------------------------------------------------------
static uint32_t g_crc;   // laufende Pruefsumme der gesendeten Zeilen

static void sxEmit(char *ln, size_t n, bool inCrc) {   // ln: Zeile ohne \n, danach ist Platz fuer \n
  ln[n++] = '\n';
  if (inCrc) g_crc = sxCrc(g_crc, (const uint8_t *)ln, n);
  Serial.write((const uint8_t *)ln, n);
}

static size_t sxFormat(const SxKey &k, const uint8_t *d, uint16_t len, char *out) {   // Wert als Text; out hat Platz
  switch (k.type) {
    case SXT_U8: case SXT_BOOL: return (size_t)snprintf(out, 16, "%u", (unsigned)d[0]);
    case SXT_U16: { uint16_t v; memcpy(&v, d, 2); return (size_t)snprintf(out, 16, "%u", (unsigned)v); }
    case SXT_I16: { int16_t v; memcpy(&v, d, 2); return (size_t)snprintf(out, 16, "%d", (int)v); }
    case SXT_U32: { uint32_t v; memcpy(&v, d, 4); return (size_t)snprintf(out, 16, "%lu", (unsigned long)v); }
    default: {  // bytes, str: Hex; leer = "-"
      static const char H[] = "0123456789abcdef";
      if (len == 0) { out[0] = '-'; out[1] = 0; return 1; }
      for (uint16_t j = 0; j < len; j++) { out[2 * j] = H[d[j] >> 4]; out[2 * j + 1] = H[d[j] & 15]; }
      out[2 * (size_t)len] = 0;
      return 2 * (size_t)len;
    }
  }
}

static void sxName(const char *src, char *dst, size_t cap) {   // druckbares ASCII, nie leer
  size_t j = 0;
  for (; src && src[j] && j + 1 < cap; j++) { unsigned char c = (unsigned char)src[j]; dst[j] = (c >= 0x20 && c < 0x7f) ? (char)c : '?'; }
  if (j == 0) dst[j++] = '?';
  dst[j] = 0;
}

static void sxHeadLines(const SaveXferInfo &info, char *ln) {   // "SAVE 1 <fw>" und "I ..."
  char nm[32];
  sxName(info.name, nm, sizeof(nm));
  bool egg = info.species < 0;
  size_t n = (size_t)snprintf(ln, SX_LINE_MAX - 2, "SAVE %d %s", SX_FORMAT, info.fw);
  sxEmit(ln, n, true);
  n = (size_t)snprintf(ln, SX_LINE_MAX - 2, "I %u %u %d %d %s", (unsigned)info.dex, (unsigned)info.dexTotal, (int)info.species, egg ? 1 : 0, egg ? "Egg" : nm);
  sxEmit(ln, n, true);
}

static void sxErr(const char *code, const char *detail) {
  Serial.print("ERR ");
  Serial.print(code);
  if (detail && detail[0]) { Serial.print(' '); Serial.print(detail); }
  Serial.println();
}

static void sxErrParse(int e, const char *bad) {
  switch (e) {
    case SXE_CRC:     sxErr("CRC", nullptr); break;
    case SXE_NEWER:   sxErr("NEWER", bad); break;
    case SXE_KEY:     sxErr("KEY", bad); break;
    case SXE_TYPE:    sxErr("TYPE", bad); break;
    case SXE_VALUE:   sxErr("VALUE", bad); break;
    case SXE_DUP:     sxErr("DUP", bad); break;
    case SXE_MISSING: sxErr("MISSING", bad); break;
    default:          sxErr("FORMAT", nullptr); break;
  }
}

// SAVEINFO: nur Kopf und Info aus dem Arbeitsspeicher, nichts wird gelesen oder geschrieben
static void sxInfo(const SaveXferInfo &info) {
  char *ln = (char *)malloc(SX_LINE_MAX);
  if (!ln) { sxErr("MEM", nullptr); return; }
  Serial.setTxTimeoutMs(SX_TX_TIMEOUT_MS);
  g_crc = 0xFFFFFFFFUL;
  sxHeadLines(info, ln);
  free(ln);
  Serial.println("DONE");
  Serial.flush();
  Serial.setTxTimeoutMs(SX_TX_TIMEOUT_IDLE);
}

// SAVEGET: der Aufrufer hat vorher pet.requestSave() gerufen, damit das NVS den aktuellen Stand hat
static void sxGet(const SaveXferInfo &info) {
  Preferences p;
  if (!p.begin("tamapoke", true)) { sxErr("NVS", nullptr); return; }
  SxImg *im = imgNew();
  char *ln = (char *)malloc(SX_LINE_MAX);
  const char *bad = "";
  if (!im || !ln) {
    sxErr("MEM", nullptr);
  } else if (!sxReadAll(p, im, &bad)) {
    sxErr("SIZE", bad);
  } else if (sxIdx("dexn") == SX_N || !im->has[sxIdx("dexn")]) {
    sxErr("MISSING", "dexn");
  } else {
    Serial.setTxTimeoutMs(SX_TX_TIMEOUT_MS);
    g_crc = 0xFFFFFFFFUL;
    sxHeadLines(info, ln);
    for (size_t i = 0; i < SX_N; i++) {
      if (!im->has[i]) continue;
      const SxKey &k = SX_TBL[i];
      if (2 * (size_t)im->len[i] + 48 >= SX_LINE_MAX) { sxErr("SIZE", k.key); break; }   // kann nicht vorkommen (precheck_711.py prueft die Tabelle), schuetzt den Zeilenpuffer
      size_t n = (size_t)snprintf(ln, 40, "K %s %s ", k.key, SX_TNAME[k.type]);
      n += sxFormat(k, im->data + im->off[i], im->len[i], ln + n);
      sxEmit(ln, n, true);
    }
    size_t n = (size_t)snprintf(ln, 40, "END %08lx", (unsigned long)(uint32_t)~g_crc);
    sxEmit(ln, n, false);
    Serial.flush();
    Serial.setTxTimeoutMs(SX_TX_TIMEOUT_IDLE);
  }
  p.end();
  free(ln);
  imgFree(im);
}

// ---------------------------------------------------------------------------------------------------------------------------------------------------
// SAVEPUT
// ---------------------------------------------------------------------------------------------------------------------------------------------------

// Schritte 2 und 3: Zeit verschieben, schreiben, zurueck lesen und vergleichen. Rueckgabe nullptr = alles geschrieben und gegengeprueft, sonst der
// Fehlercode (*detail = betroffener Schluessel). Bei WRITE ist der vorherige Stand wiederhergestellt; bei ROLLBACK ging auch das schief. Dann ist der
// Spielstand im Arbeitsspeicher weiterhin heil: TamaPoke.ino speichert ihn nach jedem gescheiterten SAVEPUT sofort neu ins NVS.
static const char *sxApply(SxImg *bk, uint32_t now, const char **detail) {
  *detail = "";
  SxImg *snap = imgNew();
  SxImg *vf = imgNew();
  const char *err = nullptr;
  Preferences p;
  bool began = false;
  if (!snap || !vf) {
    err = "MEM";
  } else if (!(began = p.begin("tamapoke", false))) {
    err = "NVS";
  } else if (!sxReadAll(p, snap, detail)) {   // der bisherige Stand muss lesbar sein (Rueckweg)
    err = "SIZE";
  } else {
    sxRebase(bk, now);
    bool done = (p.putBool("init", false) == 1);   // ab hier gilt der Spielstand als unvollstaendig
    if (!done) *detail = "init";
    if (done) done = sxWriteAll(p, bk, detail, false);
    if (done) {
      const char *other = "";
      done = sxReadAll(p, vf, &other) && sxSame(bk, vf, detail);   // Gegenpruefen: genau das, was beabsichtigt war
      if (!done && !(*detail)[0]) *detail = other;
    }
    if (done) {
      done = (p.putBool("init", true) == 1) && p.getBool("init", false);
      if (!done) *detail = "init";
    }
    if (!done) {
      err = "WRITE";
      const char *rb = "";
      bool back = sxWriteAll(p, snap, &rb, true);   // Rueckweg: so viel wie moeglich, auch wenn ein Schluessel scheitert
      back = (p.putBool("init", true) == 1) && back;   // init wird IMMER wieder 1: das laufende Spiel ist heil und wird gleich neu gespeichert; init=0 wuerde es beim naechsten Start verwerfen
      if (!back) err = "ROLLBACK";
    }
  }
  if (began) p.end();
  imgFree(vf);
  imgFree(snap);
  return err;
}

static void sxPut(uint32_t size, const SaveXferInfo &info) {
  if (size < 32 || size > SX_MAX_BYTES) { sxErr("SIZE", nullptr); return; }
  char *buf = (char *)malloc(size + 1);
  if (!buf) { sxErr("MEM", nullptr); return; }
  Serial.println("OK");
  // Empfang wie bei PUT in sdmon.cpp: Bloecke zu 2048 Byte, nach jedem Block "#"
  Serial.setTimeout(5000);
  size_t got = 0;
  bool ok = true;
  while (got < size) {
    size_t want = size - got;
    if (want > 2048) want = 2048;
    size_t n = Serial.readBytes((uint8_t *)buf + got, want);
    if (n != want) { ok = false; break; }
    got += n;
    Serial.println("#");
  }
  Serial.setTimeout(1000);
  if (!ok) { free(buf); sxErr("TIMEOUT", nullptr); return; }
  buf[size] = 0;

  // Schritt 1: pruefen (bis hierhin wurde nichts geschrieben)
  SxImg *bk = imgNew();
  if (!bk) { free(buf); sxErr("MEM", nullptr); return; }
  char bad[24];
  int e = sxParse(buf, size, sxVer(info.fw), bk, bad);
  free(buf);
  if (e != SXE_OK) { sxErrParse(e, bad); imgFree(bk); return; }

  // Schritte 2 und 3
  const char *detail = "";
  const char *err = sxApply(bk, info.nowEpoch, &detail);
  imgFree(bk);
  if (err) { sxErr(err, detail); return; }

  // Schritt 4: melden und neu starten
  Serial.println("DONE");
  Serial.flush();
  delay(300);
  ESP.restart();
}

bool saveXferCommand(const char *line, const SaveXferInfo &info) {
  if (strcmp(line, "SAVEINFO") == 0) { sxInfo(info); return true; }
  if (strcmp(line, "SAVEGET") == 0) { sxGet(info); return true; }
  if (strncmp(line, "SAVEPUT ", 8) == 0) { sxPut((uint32_t)strtoul(line + 8, nullptr, 10), info); return true; }
  return false;
}
