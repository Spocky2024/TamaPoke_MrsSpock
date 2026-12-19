#pragma once
#include <Arduino.h>
#include <Preferences.h>
#include "dex.h"  // DEX_COUNT se usa en tamanos de array mas abajo
// Bytes des Pokedex-Bitmaps (1 Bit pro Art). Mit DEX_COUNT 493 sind das 62.
// Ein aelterer, kleinerer Spielstand (49 Bytes) wird per getBytes() in den
// Anfang des groesseren Puffers geladen -- die Bit-Positionen bleiben gleich.
#define DEX_REG_BYTES ((DEX_COUNT + 7) / 8)

// 1 tick = 1 minuto de juego. Baja este valor para probar mas rapido
// (p. ej. 5000UL = las estadisticas caen 12x mas rapido).
#define PET_TICK_MS 60000UL
// Minutos de juego por nivel. Con 60, CHARMANDER evoluciona a las ~16 h
// de juego con cuidado perfecto. Baja a 1 para ver evoluciones al momento.
#define MINUTES_PER_LEVEL 60
#define EAT_ANIM_MS 2500UL
#define HEART_MS 1500UL
#define EVOLVE_ANIM_MS 5200UL              // animacion de evolucion (mas larga = mas epica)
#define CEREMONY_MS 10000UL                // duracion de la despedida en pantalla
#define FAREWELL_AGE_MIN (3UL * 24 * 60)   // se despide a los 3 dias de juego (en forma final)
#define AGE_RECORD_MIN_DAYS 3              // seit 6.94: erste Meldung "Pokemon-Alter" beim Alters-Rekord ab 3 Tagen
#define RUNAWAY_TICKS 60                   // se escapa tras 1 h con TODO a cero
// seit 7.13: Weglauf-Wurf bei jedem Pflegefehler (Pet::applyCareMiss): ab dem RUN_FROM_MISTAKE-ten Pflegefehler des laufenden Pokemon
// RUN_CHANCE_START % beim ersten Wurf, +RUN_CHANCE_STEP % je weiterem Fehler, hoechstens RUN_CHANCE_CAP % (bis 7.12: ab dem 6., 10 % + 10 % je weiterem, Deckel 50 %)
#define RUN_FROM_MISTAKE 3
#define RUN_CHANCE_START 2
#define RUN_CHANCE_STEP 3
#define RUN_CHANCE_CAP 40
#define POOP_SLOTS 5  // seit 6.77: Haeufchen-Fenster 6-11, 11-14, 14-17, 17-20, 20-21:45 Uhr (vorher 4: 8-11 ... 17-20)
#define POOP_HYG_AWAKE 3  // seit 6.79: Hygiene-Abzug je Haeufchen alle 20 Min., wach/normal (6.75: 5, vorher 10)
#define FIGHT_PERCENT 20          // Chance auf Streit beim Bluetooth-Treffen. MUSS 20 bleiben: beide Geraete entscheiden getrennt aus
                                  // derselben Zufallszahl, ein anderer Wert waere mit aelteren Staenden (20 %) uneinig (seit 6.81 wieder 20, war in 6.79/6.80 10)
#define FIGHT_KEEP_NUM 3          // seit 6.81: nach einem Streit bleiben 3/4 der vier Grundwerte (vorher 1/2)
#define FIGHT_KEEP_DEN 4
#define FIGHT_BONUS_POINTS 10     // seit 6.79: Kampfpunkte (ATK/DEF/SPD, zufaellig) nach einem Streit
#define WEIGHT_THIN_MAX 33        // Gewichtsstufe "flink" (Anzeige), normal bis 66 (OVERWEIGHT_FROM - 1)
#define FAV_EGG_PERCENT 20  // seit 6.91: 20 % Chance pro neuem Ei auf ein Favoriten-Pokemon (6.79: 25, 6.67: 15)
#define FAV_PITY_MISSES 6   // seit 7.00: nach so vielen Eiern in Folge OHNE Favorit ist das naechste Ei sicher ein Favorit (Absicherung gegen Pechstraehnen)
#define POOP_HYG_TRIP 3   // seit 6.75: dasselbe im Schrittzaehler-Ausflug (vorher 5)
#define POOP_HYG_SLEEP 2  // seit 6.84: -2 je Haeufchen im Schlaf (alle 30 Min.); 6.79: 1; 6.76: 10
#define POOP_HYG_NEW 10   // seit 7.01: Hygiene -10 in dem Moment, in dem ein neues Haeufchen erscheint (zusaetzlich zum Abzug alle 30 Min.)
#define HYG_PERIOD_MIN 30 // seit 6.84: Takt des Hygiene-Abzugs in Minuten (vorher 20)
#define GLITTER_SURE_FIGHTS 3 // seit 7.09: die ersten so vielen Kaempfe MIT Glitzer-Bonus sind sicher (6.99-7.08: nach dem dritten war das Glitzern immer beendet)
#define GLITTER_END_PCT 40     // seit 7.09: nach jedem Kampf mit Bonus ab dem dritten endet das Glitzern mit dieser Wahrscheinlichkeit in % (im Mittel 3 + 60/40 = 4,5 Kaempfe)
#define GLITTER_MIN_HYG 99 // seit 6.85: Glitzern endet, sobald die Hygiene auf 98 sinkt (6.84: schon bei 99)
#define BERRY_LOVE_MEDAL 10  // seit 6.90: 10 Lieblingsbeeren fuer die Medaille "Beeren-Liebe" (6.74: 20, vorher 30)
#define TRIP_SOLO_MAX_SEC 3660UL             // laengste Dauer eines Pokemon-Ausflugs (60 Min.) + 60 s Spielraum
#define OVERWEIGHT_FROM 67                 // > este peso: "thick"/"dick", energia cae mas rapido
#define PERFECT_DAY_MAX_CYCLE_S (30UL * 3600UL)  // seit 7.05: ein "Toller Tag"-Zyklus (Aufwachen bis Aufwachen) dauert 22 bis 26 h; ein laufender Zyklus, der aelter als 30 h ist oder in der Zukunft beginnt, ist kein sauberer Tageszyklus mehr und wird verworfen
#define STAT_RED_BELOW 25                  // seit 7.03: "roter Balkenbereich" = ein Grundwert unter 25 (rote Balken, Beduerfnis-Meldung, traurige Mimik, Schmollen/Entwicklung gesperrt, keine Herzen)

// ceremonias de fin de ciclo
enum : uint8_t { CER_NONE = 0, CER_FAREWELL, CER_RUNAWAY, CER_RELEASE };

enum PetMood : uint8_t { MOOD_HAPPY, MOOD_SAD, MOOD_EATING, MOOD_SLEEPING };

// resultado de tocar el boton de dormir/luz: la UI decide sonido/mensaje
enum SleepAction : uint8_t {
  SLEEP_LIGHTS_OUT,   // luz apagada, a dormir
  SLEEP_LIGHTS_ON,    // luz encendida, despierto
  SLEEP_NAP_START,    // power-nap iniciado
  SLEEP_NOT_YET,      // power-nap pedido pero no toca aun (cansancio/en curso)
  SLEEP_NAP_COOLDOWN, // power-nap: el cooldown de 60 min aun no ha pasado
  SLEEP_BLOCKED,      // luz: no se puede despertar entre 22-6 (silencioso, sin aviso)
  SLEEP_CONFIRM_NEEDED,  // dormir manual entre 20-22h: la UI debe preguntar antes
};

// medallas del individuo (bitmask)
enum : uint16_t {
  MED_LV10 = 1 << 0, MED_LV25 = 1 << 1, MED_LV50 = 1 << 2,
  MED_BERRY = 1 << 3, MED_STREAK7 = 1 << 4, MED_BOND = 1 << 5,
  MED_FINAL = 1 << 6, MED_FIT = 1 << 7,
};
#define MED_COUNT 8

class Pet {
public:
  // Estadisticas 0..100
  uint8_t fullness = 80;  // comida
  uint8_t joy = 80;       // felicidad
  uint8_t energy = 80;    // energia
  uint8_t hygiene = 100;  // limpieza
  uint8_t poops = 0;      // cacas en pantalla (max 3)
  uint8_t weight = 0;     // 0-100: las chuches engordan, el minijuego quema
  // genes (90-110%, se tiran al eclosionar) y entrenamiento (0-100)
  uint8_t geneAtk = 100, geneDef = 100, geneSpe = 100;
  uint8_t trAtk = 0, trDef = 0, trSpe = 0;
  uint8_t lifeTrAtk = 0, lifeTrDef = 0, lifeTrSpe = 0;  // "Top Form": version
                                     // de por vida de trAtk/trDef/trSpe, NO
                                     // se reinicia en evolve (solo en hatch)
  bool berryKnown = false;  // ya descubrio su baya favorita
  uint8_t berryLovedCount = 0;  // veces que se le dio su baya favorita (medalla: BERRY_LOVE_MEDAL)
  bool shiny = false;       // variante de color rara (se sortea en el huevo)
  uint32_t ageMinutes = 0;
  int16_t speciesId = -1;      // numero de Pokedex (1-151), -1 = huevo
  int16_t prevSpeciesId = -1;  // para la animacion de evolucion
  uint8_t careMistakes = 0;   // descuidos: cada uno retrasa la evolucion 1 nivel
  // seit 7.01: Verspaetung der letzten Entwicklung in Leveln (NVS "evolate"). Wird eine Entwicklung spaeter als moeglich ausgefuehrt, bleibt der
  // Abstand zur naechsten Entwicklung erhalten: Schwelle = Tabellen-Level + Pflegefehler + evoLate (siehe evoNeededLevel()). Neues Ei/Schluepfen: 0
  uint8_t evoLate = 0;
  uint32_t weightGreenSinceEpoch = 0;  // "Top Form": 0 = no esta en verde
                                         // ahora mismo; si no, desde cuando
                                         // lleva ininterrumpido en verde
  // "Toller Tag" v2: un ciclo va de un despertar al siguiente despertar.
  // Se concede solo si NINGUNO de los cuatro valores cayo a <=10 en TODO
  // el ciclo (de dia o de noche -- de noche no hay descuidos formales, asi
  // que se vigila el valor directamente). perfectDayClean tambien decide
  // el tachado visual: tachado en cuanto se pone en falso, sea de dia o de
  // noche
  // seit 7.04: Grenze nicht mehr <= 10, sondern < 25 (STAT_RED_BELOW, roter Balkenbereich): im ganzen Zyklus darf kein Balken je rot werden.
  // Der Pflegefehler (applyCareMiss) bleibt davon unberuehrt bei <= 10
  // seit 7.05: entwertet wird der Zyklus ausserdem, sobald das Pokemon schlaeft UND das Licht an ist (Albtraeume, Meldung "Albtraeume...");
  // die Pruefung laeuft in JEDER Minute, auch im Schlaf (live und offline), damit jedes Aufwachen erkannt wird -- auch wenn das Pokemon
  // von selbst eingeschlafen ist (bis 7.04 wurde dann nichts vergeben und der Zyklus nie neu gestartet)
  uint32_t perfectDayCycleStart = 0;  // 0 = aun no hubo ningun despertar
                                        // (un huevo recien nacido no cuenta
                                        // el tiempo hasta el primer despertar)
  bool perfectDayClean = true;        // el ciclo ACTUAL sigue sin ningun
                                        // valor <25 hasta ahora (seit 7.04; bis 7.03: <=10)
  bool perfectDayWasSleeping = false;  // para detectar la transicion
                                         // dormido->despierto (un despertar)
  bool perfectDayManualClock = false;  // nur waehrend applyClock(): ein durch die
                                         // manuelle Uhrzeit ausgeloester Schlaf-/Wach-
                                         // Wechsel zaehlt NICHT (nicht gespeichert)
  uint32_t finalFormSinceEpoch = 0;  // "Endform": desde cuando la especie
                                       // ACTUAL es una forma final (24h
                                       // rodantes); 0 = no es forma final
                                       // ahora mismo (o aun no se ha fijado)
  uint32_t hatchEpoch = 0;         // cuando salio del huevo esta cria (nunca
                                     // se reinicia salvo con el proximo huevo);
                                     // para la gracia de 24h antes del primer
                                     // streak/record
  uint8_t weekday = 0;             // 0=domingo..6=sabado; ajustable a mano,
                                    // avanza solo al cruzar la medianoche
  uint32_t weekdayLastDay = 0;     // ultimo "today()" en que se actualizo
  bool sleeping = false;
  bool lightsOut = false;  // luz apagada a mano (independiente de 'sleeping': se
                            // puede dormir a la fuerza a las 22h sin luz apagada)
  bool tripActive = false;      // en sincronia con tripOpen (TamaPoke.ino);
                                  // no se persiste, un ausflug no sobrevive
                                  // a un apagon de todos modos
  bool tripActiveFlag = false;  // SI se persiste, solo para poder detectar
                                  // en el siguiente arranque que el aparato
                                  // se apago de golpe (boton) durante un
                                  // ausflug -- entonces se muestra un aviso
  // "Treffen" (Bluetooth): absichtlich NICHT persistiert -- ein Abschalten
  // waehrend der 3 Minuten soll den Zugewinn verlieren (siehe Vorgabe)
  bool visiting = false;          // Besuchszeit laeuft gerade (blockiert
                                    // Handlungen wie eine Zeremonie)
  bool visitIsHost = false;       // true = das andere Pokemon besucht UNS
                                    // (bleibt im Bild); false = UNSER
                                    // Pokemon ist unterwegs (verlaesst das Bild)
  uint32_t visitEndEpoch = 0;     // 0 = kein Besuch aktiv
  int16_t visitPartnerDex = 0;
  uint8_t visitPartnerFullness = 0, visitPartnerJoy = 0, visitPartnerEnergy = 0, visitPartnerHygiene = 0;
  bool visitPartnerWasNew = false;  // fuer die Begegnungs-Anzeige ("NEU")
  bool visitFighting = false;       // Streit statt Spielen (FIGHT_PERCENT, ausser bei Beeren-Geschenk)
  int8_t visitBerryDelta = 0;       // +1 = Beere geschenkt bekommen, -1 = verschenkt, 0 = keine

  uint32_t tripSoloEndEpoch = 0;  // "Pokemon-Ausflug" (mandar al bicho solo):
                                    // 0 = inactivo; si no, cuando termina el
                                    // temporizador. A DIFERENCIA del ausflug
                                    // normal, esto SI se persiste: debe
                                    // seguir corriendo tras un apagon,
                                    // siempre que no se haya cruzado la
                                    // franja de sueno forzado (22-6h)
  uint8_t tripSoloCount = 0;      // veces enviado solo HOY (maximo 5)
  uint32_t tripSoloDay = 0;       // dia (today()) al que corresponde tripSoloCount (seit 6.71 nur noch Altbestand/Info)
  uint32_t tripSoloDayEndEpoch = 0;  // seit 6.71: Ende des Zaehlfensters von tripSoloCount (naechste Mitternacht,
                                     // RTC-Zeit); beim manuellen Uhrverstellen mit Restzeit mitverschoben
  bool everSoloEvent1 = false;    // alternativa para "Rendezvous"
  bool everSoloEvent5 = false;    // alternativa para "Vagabund"
  bool everSoloEvent6 = false;    // seit 6.79: alternativa para "Beeren-Liebe" (Ausflug-Ereignis 6: Busch mit Beeren)
  bool stepsThisInterval = false;  // se puso a true si hubo pasos desde la
                                     // ultima vez que se decidio si baja la
                                     // alegria; TamaPoke.ino lo activa
  bool stepsForWeight = false;  // igual que stepsThisInterval, pero con su
                                  // propia ventana fija de 3 min (para el peso)
  bool stepsForEnergy = false;  // ventana fija de 7 min (para la energia)
  bool stepsForHunger = false;  // ventana fija de 5 min (para el hambre)
  uint32_t lastSeenEpoch = 0;   // ultima hora RTC vista (para progresion offline)
  uint8_t ceremony = CER_NONE;  // despedida/escapada/liberacion en curso
  uint8_t lastEnd = CER_NONE;   // como acabo la anterior (afecta al huevo)
  uint8_t dexReg[DEX_REG_BYTES] = { 0 };  // pokedex de criados (bitmap, ceil(DEX_COUNT/8))
  uint8_t dexMedals[DEX_COUNT + 1] = { 0 };   // por especie (indice 1-DEX_COUNT): medallas ganadas
                                     // alguna vez con ella, se queda aunque el bicho
                                     // actual se vaya (persistente, no del individuo)
  uint16_t dexEncounters[DEX_COUNT + 1] = { 0 };  // "Begegnungen": nada lo incrementa aun
  uint16_t dexBattleTotal[DEX_COUNT + 1] = { 0 };  // combates totales (como rival Y como
                                           // propio bicho, ambos cuentan)
  uint16_t dexBattleWins[DEX_COUNT + 1] = { 0 };    // victorias de esta especie en esos combates
  uint16_t dexRaised[DEX_COUNT + 1] = { 0 };      // veces criada por el jugador (hatch/evolve)
  uint32_t totalSteps = 0;   // pasos acumulados en Ausflug/Trip (toda la vida
                              // del guardado, no del individuo); base para
                              // futuros encuentros durante el paseo
  uint32_t stepsToday = 0;   // pasos del dia natural en curso
  uint32_t stepsDay = 0;     // dia (epoch/86400) al que corresponde stepsToday
  uint16_t magicBerries = 0; // bayas magicas en posesion (premio de encuentros)
  bool bigTripDone = false;   // para "Vagabund": >=3000 pasos en UN ausflug
  uint32_t stepsSinceHatch = 0;  // para "Vagabund": pasos totales desde el
                                   // ultimo huevo (a diferencia de totalSteps,
                                   // que es de toda la partida)
  // etapa del pokedex (1-10, u 11 para la etapa final) -- calculo numerico
  // puro, en sincronia con pokedexTier() del .ino (misma formula)
  uint8_t pokedexTierNum() const {
    uint16_t reg = registeredCount();
    if (reg >= DEX_COUNT) return 11;
    int pct = reg * 100 / DEX_COUNT;
    int stage = (pct == 0) ? 1 : ((pct - 1) / 10) + 1;
    if (stage > 10) stage = 10;
    return (uint8_t)stage;
  }
  // avisa (banner tipo medalla) si se acaba de subir de etapa
  void checkPokedexTierUp() {
    uint8_t t = pokedexTierNum();
    if (t > lastPokedexTier) {
      lastPokedexTier = t;
      pushAchievement(3, t);
      save();  // igual que las otras tres notificaciones: persiste ya, no espera al siguiente save() de otro lado
    }
  }
  // marca una especie como "vista" en el dex, SIN tocar el registro shiny
  // (a diferencia de registerSpecies, que usa el shiny del bicho actual --
  // no vale para un encuentro salvaje ajeno durante un ausflug)
  void registerSeen(int16_t dex) {
    if (dex < 1 || dex > DEX_COUNT) return;
    dexReg[(dex - 1) >> 3] |= (1 << ((dex - 1) & 7));
    checkPokedexTierUp();
  }
  // ajuste manual del dia de la semana: fija tambien la referencia a "hoy"
  // para que el avance automatico no lo vuelva a subir de mas al momento
  void setWeekday(uint8_t wd) {
    weekday = wd % 7;
    weekdayLastDay = lastSeenEpoch ? lastSeenEpoch / 86400 : 0;
    save();
  }
  // fija un favorito (0..2) y guarda; no valida rango del dex, eso lo hace
  // quien llama
  void setFavorite(uint8_t slot, int16_t dex) {
    if (slot > 2) return;
    favorites[slot] = dex;
    save();
  }
  // vinculo por caminar en un ausflug (+1 cada 1000 pasos); usa el mismo
  // tope por hora que el resto de fuentes de vinculo
  void addTripBond() { addBond(1); }
  // resta vinculo directamente (sin pasar por el tope por hora, que solo
  // aplica a ganancias); nunca baja de 0
  void loseBond(uint8_t amt) { bond = (bond > amt) ? bond - amt : 0; }
  // fester Bindungsgewinn ohne Stundendeckel (seit 6.68: Pokemon-Ausflug-Ereignisse +5)
  void addBondFixed(uint8_t amt) { bond = (uint8_t)((bond + amt) > 100 ? 100 : (bond + amt)); }
  void requestSave() { save(); }  // wrapper publico: save() es privado
  bool everGot2BerriesOneTrip = false;  // para "Rendezvous": 2 bayas en UN ausflug
  uint8_t dexShinyReg[DEX_REG_BYTES] = { 0 };  // criados en version shiny (bitmap, ceil(DEX_COUNT/8))
  int16_t favorites[3] = { 1, 4, 7 };  // 3 favoritos para la portada del
                                          // pokedex y para el sorteo de huevo
  uint8_t lastPokedexTier = 1;  // ultima etapa avisada (para no repetir el banner)
  uint8_t favMiss = 0;          // seit 7.00: Eier in Folge ohne Favorit (NVS "favmiss"); bei FAV_PITY_MISSES ist das naechste Ei ein Favorit
  // racha de cuidado diario (del jugador: persiste entre crianzas)
  uint16_t streak = 0, bestStreak = 0;
  uint8_t petStreak = 0;  // igual que streak, pero solo del bicho actual (para
                           // la medalla "7 Days Streak"); streak/bestStreak
                           // siguen sin atarse a ningun individuo, como antes
  uint32_t lastCareDay = 0;
  uint32_t lastReleaseDay = 0;  // ultimo dia en que se "solto" un pokemon
                                  // (limite: solo una vez por dia natural)
  uint32_t releaseLockUntilEpoch = 0;  // seit 6.69: Entlass-Sperre bis zur naechsten Mitternacht (RTC-Zeit),
                                         // beim manuellen Uhrverstellen mit Restzeit mitverschoben (guardClockJump)
  // vinculo (del bicho: sube lento con cuidado, se resetea al nacer otro)
  uint8_t bond = 0;
  char nick[24] = "";    // apodo (vacio = nombre de especie); 24 bytes para
                           // que quepan hasta 11 caracteres visibles aunque
                           // TODOS sean umlauts (2 bytes cada uno)
  // medallas: del individuo + contador acumulado entre todas las crianzas
  uint16_t medals = 0, totalMedals = 0;
  // cola de celebraciones (medallas + hitos), se consume una a una en la
  // pantalla principal: kind 0=medalla (value=bit), 1=hito de pasos
  // (value=100000,200000...), 2=record de racha (value=dias), 3=etapa del pokedex,
  // 4=record de edad del pokemon (value=dias, seit 6.94)
  static const uint8_t ACHV_QUEUE_SIZE = 8;
  uint8_t achvKind[ACHV_QUEUE_SIZE] = { 0 };
  uint32_t achvValue[ACHV_QUEUE_SIZE] = { 0 };
  uint8_t achvCount = 0;
  void pushAchievement(uint8_t kind, uint32_t value) {
    if (kind == 2 || kind == 4) {  // record de racha / de edad: actualiza la ya en cola en vez de amontonar
      for (uint8_t i = 0; i < achvCount; i++) {
        if (achvKind[i] == kind) { achvValue[i] = value; return; }
      }
    }
    if (achvCount >= ACHV_QUEUE_SIZE) return;  // cola llena: se pierde (muy raro)
    achvKind[achvCount] = kind;
    achvValue[achvCount] = value;
    achvCount++;
  }
  void advanceAchievement() {  // la pantalla principal la llama al agotarse el tiempo
    if (achvCount == 0) return;
    for (uint8_t i = 1; i < achvCount; i++) {
      achvKind[i - 1] = achvKind[i];
      achvValue[i - 1] = achvValue[i];
    }
    achvCount--;
    save();  // persiste ya: si se apaga justo despues, no debe reaparecer lo ya visto
  }
  uint16_t gameHi = 0;      // record del minijuego de la pelota (sin limite
                              // de tiempo, tiene mas sentido un record ahi
                              // que en el entrenamiento, que si lo tiene)
  uint16_t pokemonDefeated = 0;  // contador general de combates ganados
  uint8_t winStreak = 0;         // victorias seguidas en combate (se reinicia
                                   // con cualquier derrota); para "Champion"
                                   // basta con winStreak>=10, ya que medals
                                   // conserva el bit para siempre una vez puesto

  void begin();                 // carga estado de NVS (o crea el primer huevo)
  void update(uint32_t nowMs);  // llamar en cada loop()

  // Acciones (botones tactiles)
  bool feed();              // baya roja (compatibilidad)
  bool feedBerry(uint8_t color);  // 0 roja, 1 azul, 2 verde; false si esta lleno o bloqueado
  // Cooldown aktiv? Schuetzt zusaetzlich gegen eine verfaelschte RTC-Zeit
  // (z.B. I2C-Lesefehler): kein Cooldown im Spiel dauert laenger als 30
  // Minuten, also gilt alles ueber 2h "Zukunft" als defekter Zeitstempel
  // und wird als abgelaufen behandelt statt dauerhaft zu blockieren
  bool cooldownActive(uint32_t deadline) const {
    if (!deadline || !lastSeenEpoch || lastSeenEpoch >= deadline) return false;
    return (deadline - lastSeenEpoch) <= 7200UL;
  }
  bool berryOnCooldown() const {  // true = bloqueado por el cooldown de 5 min
    if (fullness < 25) return false;  // hambre real: salta el cooldown
    return cooldownActive(berryCooldownUntilEpoch);
  }
  bool feedCandy();
  bool lovesBerry(uint8_t color) const {
    return !isEgg() && (speciesId % 3) == color;  // gusto oculto por especie
  }
  uint8_t playResult(uint8_t score);  // recompensa del minijuego (entrena VEL); devuelve el aumento real aplicado
  void resetCooldowns();  // seit 6.80: Beere/Baden/Streicheln/Nickerchen-Sperre + Gewicht-100-Zaehler loeschen (neues Ei, Schluepfen)
  uint8_t fightBonus(uint8_t &which);  // auch fuer Ausflug-Ereignis 2 und 4 (seit 6.81)
  void meetingBond() { addBond(1); }   // seit 6.84/6.86: friedliches Treffen (ohne Streit) +1 Bindung; addBond() ist privat, daher dieser oeffentliche Zugang
  uint8_t sleepHungerMin() const;   // seit 6.81: Hunger im Schlaf -1 alle 20/15/10 Min. je nach Gewicht
  uint8_t awakeHungerMin() const;   // seit 6.81: Hunger wach -1 alle 12/8 Min. je nach Gewicht
  uint8_t sleepJoyMin() const;      // seit 6.81: Freude im Schlaf -1 alle (25 - Pflegefehler) Min., mindestens 1  // seit 6.79: Streit-Belohnung +10 auf zufaelligen Kampfwert
  uint8_t trainStrength(uint16_t hits);  // saco de entrenamiento (entrena FUE)
  uint8_t battleResult(bool won, int16_t oppDex, uint8_t blockedHits);  // recompensa/castigo tras un
                                                  // combate; victoria cuenta
                                                  // para la medalla "Champion"
  void registerBattle() { if (battleCount < 255) battleCount++; }  // para "Top Form"
  void addSteps(uint32_t n);  // ausflug/trip: acumula total y del dia, guarda
  // baya magica: rellena por completo el valor elegido (0 hambre, 1 alegria,
  // 2 energia, 3 higiene). Devuelve false si no hay ninguna o no se puede
  bool eatMagicBerry(uint8_t which) {
    if (magicBerries == 0 || ceremony != CER_NONE || isEgg()) return false;
    magicBerries--;
    if (which == 0) fullness = 100;
    else if (which == 1) joy = 100;
    else if (which == 2) energy = 100;
    else if (which == 3) hygiene = 100;
    save();
    return true;
  }

  // stats de combate: base real de gen 1 x genes + nivel + entrenamiento
  uint16_t atkStat() const;
  uint16_t defStat() const;
  uint16_t speStat() const;
  void play();
  uint8_t hourNow() const { return hourAt(lastSeenEpoch); }  // hora real 0-23 (13 si no hay reloj)
  bool napping() const { return napUntil != 0; }
  uint32_t napSecondsLeft() const {  // para el contador en pantalla, redondeado hacia arriba
    if (!napUntil) return 0;
    uint32_t n = millis();
    uint32_t left = napUntil > n ? napUntil - n : 0;
    return (left + 999) / 1000;
  }
  SleepAction sleepTap();  // toca la zona de dormir: decide luz/nap segun hora+estado
  void confirmSleep() {    // nach "Ja" auf die 20-22h-Bestaetigungsfrage
    if (!sleeping) { sleeping = true; sleepStartMiss(lastSeenEpoch); }   // seit 7.01: Haeufchen beim Schlafenlegen = Pflegefehler
    lightsOut = true;
    checkPerfectDayCycle(lastSeenEpoch);
    save();
  }
  bool clean();  // false si esta en cooldown (30 min entre banos)
  bool bathOnCooldown() const {
    return cooldownActive(bathCooldownUntilEpoch);
  }
  bool caress();  // tocar al bicho; false si esta en cooldown (o dormido/huevo/ceremonia)
  void eggTap();  // tocar el huevo: 3 toques y eclosiona
  void newEgg();   // empezar de cero con un inicial aleatorio
  void healReleaseLock();  // Entlass-Sperre auf hoechstens 24 h Zukunft kappen (seit 6.69)
  void healFutureStamps();  // seit 6.71: Zeitstempel in der Zukunft (z.B. nach RTC-Reset) heilen, beim Start aufgerufen
  bool tripSoloTryCount();  // seit 6.71: Pokemon-Ausflug-Tageslimit (5): true = erlaubt und mitgezaehlt, false = Limit
  bool release();  // soltar (pulsacion larga + confirmar); false si ya se solto hoy
  void syncClock(uint32_t nowEpoch);  // aplica el tiempo transcurrido apagado
  void setClock(uint32_t nowEpoch);   // fija la hora sin aplicar progresion
  void setClockManual(uint32_t nowEpoch);  // wie setClock, aber fuer die manuelle Uhr-Einstellung:
                                             // Schlaf-/Wachwechsel dadurch vergibt keine Medaille
  void guardClockJump(uint32_t deltaMinAbs, uint32_t oldEpoch);  // llamar SOLO tras un ajuste manual desde los
                            // ajustes (nunca desde comandos de depuracion):
                            // evita fabricar dias/rachas/peso-verde de la nada.
                            // deltaMinAbs = magnitud del ajuste en minutos
                            // (valor absoluto), decide si es una correccion
                            // pequena (se respeta) o un salto grande (se reinicia)
  void startFarewell();  // tambien usable desde la consola serie (BYE)
  void startRunaway();   // tambien usable desde la consola serie (RUN)

  bool isEgg() const { return speciesId < 0; }
  uint8_t eggCracks() const { return eggTaps; }
  bool eating() const { return millis() < eatUntil; }
  bool showHeart() const { return millis() < heartUntil; }
  // Restzeit fuer die Optik B (nur lesend, aendert nichts am Spiel)
  uint32_t eatLeftMs() const { uint32_t n = millis(); return eatUntil > n ? eatUntil - n : 0; }
  uint32_t heartLeftMs() const { uint32_t n = millis(); return heartUntil > n ? heartUntil - n : 0; }
  bool evolving() const { return millis() < evolveUntil; }
  float evolveT() const {     // progreso de la animacion de evolucion 0..1
    uint32_t n = millis();
    uint32_t left = evolveUntil > n ? evolveUntil - n : 0;
    return 1.0f - (float)left / (float)EVOLVE_ANIM_MS;
  }
  // seit 7.01: Level, ab dem die naechste Entwicklung moeglich ist = Tabellen-Level + Pflegefehler + Verspaetung der vorigen Entwicklung (evoLate).
  // 0, wenn es nichts zu entwickeln gibt (Ei, Endform). Kann ueber 255 liegen (dann nie erreichbar)
  uint16_t evoNeededLevel() const;
  bool canEvolveNow() const;  // condiciones de evolucion cumplidas (lista)
  void evolve();              // dispara la transformacion (la llama un toque del usuario)
  bool canFarewellNow() const;  // forma final + 7 dias: lista para despedirse (boton)
  bool canRunawayNow() const;   // abandono total 1h: lista para escaparse (boton triste)
  bool blocked() const { return ceremony != CER_NONE || visiting; }  // wie
                                    // eine Zeremonie: keine Handlungen ausser
                                    // zur Uhr wischen
  // el usuario decide en un dialogo; "mantener/quedaros" pospone y re-ofrece luego
  bool wantEvolveButton() const { return canEvolveNow() && !evoDeclinedOnce && !canRunawayNow(); }
  // seit 6.82: Die Verabschiedung wird nur EINMAL angeboten (goldener Knopf im Hauptbildschirm). Wer ablehnt, findet
  // sie danach als Button "Verabschieden" auf der Fortschrittsseite (wie bei der Entwicklung); keine Wiederholung nach einem Tag mehr
  bool wantFarewellButton() const { return canFarewellNow() && !farDeclinedOnce && !canRunawayNow(); }
  void declineEvolve() { evoDeclinedLv = level(); evoDeclinedOnce = true; }  // no se reofrece mas solo
  void declineFarewell() { farDeclinedOnce = true; requestSave(); }  // seit 6.82: einmalig, kein erneutes Anbieten
  bool farDeclinedOnceValue() const { return farDeclinedOnce; }      // nur lesen (Diagnose-Befehl FAREWELL, Fortschrittsseite)
  // seit 6.82: Alters-Rekord in Tagen (hoechstes Alter, das ein Pokemon je erreicht hat), erste Statusseite
  uint16_t bestAgeDaysNow() const;
  // seit 6.84: Glitzern nach dem Putzen. glitterOn wird beim Putzen mit Hygiene >= 90 vorher gesetzt (dann 100). Es gilt, bis ein Haeufchen
  // erscheint oder die Hygiene auf 98 sinkt (seit 6.85; in 6.84 schon bei 99), also solange sie mindestens GLITTER_MIN_HYG (99) ist;
  // danach wird das Merkmal geloescht (updateGlitter in tick/syncClock)
  bool glittering() const { return glitterOn && hygiene >= GLITTER_MIN_HYG && poops == 0; }
  void updateGlitter() { if (glitterOn && !(hygiene >= GLITTER_MIN_HYG && poops == 0)) { glitterOn = false; glitterFights = 0; } }
  // seit 6.99: wird beim Kampfstart aufgerufen, wenn der Kampf MIT Glitzer-Bonus beginnt (der laufende Kampf hat den Bonus in jedem Fall).
  // seit 7.09: die ersten GLITTER_SURE_FIGHTS (3) Kaempfe mit Bonus sind sicher; nach jedem Kampf ab dem dritten endet das Glitzern mit
  // GLITTER_END_PCT (40) % Wahrscheinlichkeit, sonst gibt es den naechsten Kampf mit Bonus (6.99-7.08: nach dem dritten immer beendet). Im Mittel
  // 3 + 0,6/0,4 = 4,5 Kaempfe mit Bonus. Ein neues Glitzern entsteht nur durch Putzen (clean() setzt den Zaehler zurueck)
  void glitterFightUsed() {
    if (!glitterOn) return;
    if (glitterFights < 255) glitterFights++;
    if (glitterFights >= GLITTER_SURE_FIGHTS && random(100) < GLITTER_END_PCT) { glitterOn = false; glitterFights = 0; }
    requestSave();
  }
  uint8_t glitterFightsValue() const { return glitterFights; }  // nur lesen (Tests, Diagnose)
  void markRunReady() { if (neglectTicks >= RUNAWAY_TICKS && runReadyAgeMin == 0 && !isEgg()) runReadyAgeMin = ageMinutes ? ageMinutes : 1; }
  uint32_t recordAgeMin() const { return (runReadyAgeMin && runReadyAgeMin < ageMinutes) ? runReadyAgeMin : ageMinutes; }
  void updateAgeRecord(bool announce = true);   // seit 6.94: announce -> Banner "Pokemon-Alter" ab AGE_RECORD_MIN_DAYS
  // primera partida: el jugador elige inicial (Bulbasaur/Charmander/Squirtle)
  bool awaitingStarter() const { return starterPick; }
  void chooseStarter(int16_t dex) { eggTarget = dex; starterPick = false; save(); }
  void factoryReset() { prefs.clear(); }  // borra la NVS (test: comando serie WIPE)
  void dbgRunawayReady() { fullness = joy = energy = hygiene = 0; neglectTicks = RUNAWAY_TICKS; }  // test
  uint8_t level() const;  // curva no lineal, ver implementacion en pet.cpp
  // minutos de edad necesarios para alcanzar targetLv (misma curva que
  // level()); usado por el comando de prueba serie "LVL n"
  static uint32_t minutesForLevel(uint16_t targetLv);
  // minutos ya transcurridos en el nivel actual, y duracion total de ese
  // nivel (para la barra de progreso) -- misma curva que level()
  void levelProgress(uint32_t &into, uint32_t &total) const;
  bool isRegistered(int16_t dex) const {
    return dex >= 1 && dex <= DEX_COUNT && (dexReg[(dex - 1) >> 3] & (1 << ((dex - 1) & 7)));
  }
  bool isShinyRegistered(int16_t dex) const {
    return dex >= 1 && dex <= DEX_COUNT && (dexShinyReg[(dex - 1) >> 3] & (1 << ((dex - 1) & 7)));
  }
  uint16_t registeredCount() const;
  bool lineHasUnregistered(int16_t base) const;
  uint8_t eggRarity() const;       // rareza del huevo actual (sin revelar especie)
  int16_t eggDex() const { return eggTarget; }  // seit 6.88: bereits ausgewuerfelte Art des Eis (fuer die Landschaft; nicht anzeigen!)
  int16_t pickEggSpecies();        // publica para poder simular tiradas (EGGS); seit 7.00 zaehlt sie die Eier ohne Favorit (favMiss)
  uint8_t favMissCount() const { return favMiss; }       // seit 7.00: Eier in Folge ohne Favorit (Tests, EGGS-Simulation)
  void setFavMissCount(uint8_t n) { favMiss = n; }       // seit 7.00: nur fuer die EGGS-Simulation (Zaehler danach zurueckstellen)
  uint8_t lowestStat() const { return min(min(fullness, joy), min(energy, hygiene)); }
  bool anyStatRed() const { return lowestStat() < STAT_RED_BELOW; }   // seit 7.03: mindestens ein Grundwert im roten Balkenbereich (< 25)
  PetMood mood() const;
  // progreso de la ceremonia de despedida/escapada, 0..1 (para animarla)
  float ceremonyT() const {
    if (ceremony == CER_NONE) return 0.0f;
    uint32_t n = millis();
    uint32_t left = ceremonyUntil > n ? ceremonyUntil - n : 0;
    return 1.0f - (float)left / (float)CEREMONY_MS;
  }

  // racha / vinculo / medallas / nombre
  void rename(const char *name);
  bool hasMedal(uint16_t m) const { return medals & m; }
  // seit 6.97: Voraussetzungen der drei Medaillen, die ein Ausflug-Ereignis freischalten kann (gemeinsam mit checkMedals genutzt)
  bool condVagabund() const { return (bigTripDone && stepsSinceHatch >= 10000) || everSoloEvent5; }
  bool condRendezvous() const { return everGot2BerriesOneTrip || everSoloEvent1; }
  bool condBeerenLiebe() const { return berryLovedCount >= BERRY_LOVE_MEDAL || everSoloEvent6; }
  // seit 6.97: true, wenn das Ausflug-Ereignis ev (0, 4 oder 5) die Medaille noch freischalten wuerde -- die Medaille fehlt
  // und ihre andere Bedingung (Schrittzaehler-Ausflug, Lieblingsbeeren) ist auch noch nicht erfuellt
  bool soloEventMedalOpen(uint8_t ev) const {
    if (ev == 0) return !(medals & MED_LV25) && !condRendezvous();
    if (ev == 4) return !(medals & MED_LV10) && !condVagabund();
    if (ev == 5) return !(medals & MED_BERRY) && !condBeerenLiebe();
    return false;
  }
  int careBonus() const;  // mejora del huevo por racha + vinculo

  // guardado periodico diferido: tick() marca pendiente y el loop lo vuelca
  // cuando la pantalla esta atenuada/apagada (la escritura a flash congela
  // ~1s ambos cores: asi no se ve ni corta el tactil)
  bool savePending() const { return pendingSave; }
  void flushSave();

private:
  Preferences prefs;
  uint32_t lastTick = 0;
  uint32_t eatUntil = 0;
  uint32_t heartUntil = 0;
  uint32_t evolveUntil = 0;
  uint32_t caressCooldownUntilEpoch = 0;  // cooldown de caricias (15 min), en
                                           // hora real y persistido: apagar y
                                           // encender ya no sirve para saltarselo
  uint32_t berryCooldownUntilEpoch = 0;   // cooldown entre bayas (5 min);
                                           // NO aplica a las chuches, y se
                                           // salta si fullness<25 (hambre real)
  int16_t eggTarget = 1;       // dex oculto que saldra del huevo
  bool eggShiny = false;       // sorpresa sorteada al crear el huevo
  uint8_t eggTaps = 0;
  uint8_t mistakeCooldown = 0;
  uint8_t weightCapCooldown = 0;  // como mistakeCooldown, pero para la
                                    // penalizacion de vinculo por peso=100
  uint8_t levelAtLastMistake = 0;  // ya no se usa para medallas, se queda por
                                     // compatibilidad con guardados viejos
  uint32_t lastMistakeEpoch = 0;   // para "Perfektionist": 48h sin descuidos
  uint8_t trainCount = 0;    // veces que se completo el saco (para "Top Form")
  uint8_t battleCount = 0;   // veces que se combatio (para "Top Form")
  uint8_t gameCount = 0;     // veces que se jugo el minijuego (para "Top Form")
  uint8_t ticksSinceSave = 0;
  bool pendingSave = false;     // guardado periodico pendiente de volcar
  uint8_t evoDeclinedLv = 0;    // ya no controla el reofrecimiento (ver
                                  // evoDeclinedOnce), se queda por compatibilidad
  bool evoDeclinedOnce = false;  // tras rechazar UNA vez, el boton automatico
                                   // no vuelve a aparecer -- solo se puede
                                   // evolucionar ya tocando el aviso verde
                                   // en la cuarta pagina de estado
  bool farDeclinedOnce = false;  // seit 6.82: "Zusammen bleiben" gewaehlt -> Abschied nur noch ueber den Button der Fortschrittsseite
  uint16_t bestAgeDays = 0;      // seit 6.82: Alters-Rekord in Tagen (bleibt ueber alle Pokemon)
  bool glitterOn = false;        // seit 6.84: Glitzer-Merkmal (siehe glittering())
  uint8_t glitterFights = 0;     // seit 6.99: Kaempfe mit Glitzer-Bonus seit Beginn des aktuellen Glitzerns (NVS "glfight")
  bool starterPick = false;     // primera partida: esperando que el jugador elija inicial
  uint8_t neglectTicks = 0;
  // seit 6.95: Alter (in Minuten) in dem Moment, in dem das Pokemon weglaufbereit wurde (neglectTicks == RUNAWAY_TICKS, ein
  // Einwegschalter); 0 = (noch) nicht gesetzt. Das echte Alter laeuft weiter (Level, Takte), aber fuer den Alters-Rekord und
  // die Meldung "Pokemon-Alter" zaehlt nur dieser Wert: ein Pokemon, das ohnehin weggelaufen waere, sammelt keine Rekord-Tage.
  uint32_t runReadyAgeMin = 0;
  uint16_t goodTicks = 0;  // racha bien cuidado: forja la DEF
  uint32_t ceremonyUntil = 0;
  uint8_t bondThisHour = 0;    // tope por hora de subida de vinculo
  uint32_t bondHourRef = 0;    // hora (epoch/3600) a la que corresponde bondThisHour
  uint32_t napUntil = 0;           // millis() en el que termina el power-nap (0 = no hay)
  uint32_t napCooldownUntilEpoch = 0;  // hora RTC hasta la que no se puede hacer otro nap (0 = sin cooldown);
                                        // en epoca real (persistida) para que apagar y encender no sirva de truco
  uint32_t bathCooldownUntilEpoch = 0;  // igual, pero para el bano (30 min)
  uint8_t poopSlotsDone = 0;   // bitmask: que franjas de caca (0=6-11h,1=11-14h,2=14-17h,3=17-20h,4=20-21:45h) ya paso hoy
  uint32_t poopDay = 0;        // dia (today()) al que corresponde poopSlotsDone; se reinicia al cambiar de dia

  // ventanas horarias del ciclo dia/noche (mismo criterio que sceneHour() del .ino)
  uint8_t hourAt(uint32_t epoch) const { return epoch ? (uint8_t)((epoch / 3600) % 24) : 13; }
  static bool inLightsWindow(uint8_t h) { return h >= 20 || h < 8; }       // Licht aus/an posible (era 18:00)
  static bool inFreeToggleWindow(uint8_t h) {                             // dormir/despertar libremente
    return (h >= 6 && h < 8) || (h >= 20 && h < 22);
  }

  uint32_t today() const { return lastSeenEpoch ? lastSeenEpoch / 86400 : 0; }
  void reconcileSleepState();  // corrige wach/durmiendo tras un salto de hora
  // seit 7.01: gemeinsamer Pflegefehler (vorher dreimal gleich im Code: tick, Offline-Nachrechnen, Nachtrag beim Aufwachen)
  void applyCareMiss(uint32_t epoch);
  // seit 7.01: Pflegefehler beim ECHTEN Einschlafen (freiwillig 20-22 Uhr, automatisch ab 22 Uhr; live und beim Nachrechnen; kein Nickerchen),
  // wenn mindestens ein Haeufchen liegt: genau einer pro Einschlafen, unabhaengig vom Abklingen. Nicht bei manueller Uhr-Einstellung
  void sleepStartMiss(uint32_t epoch);
  // seit 7.01: Pflegefehler SOFORT (jeden Frame aus update()), sobald ein Wert <= 10 ist -- auch wenn ein Ereignis ihn zwischen zwei Minuten-Takten
  // dorthin gebracht hat (Ausflug-Ereignis, Streit, Kampf, Spiel ...). Nur wach; mit Abklingen wie der Minuten-Takt.
  // seit 7.04: entwertet hier ausserdem "Toller Tag", sobald ein Wert unter 25 liegt (roter Balken); der Pflegefehler bleibt bei <= 10
  void checkCareMissNow();
  void registerCare();   // primer cuidado del dia: racha + vinculo
  void addBond(uint8_t amt);
  void checkMedals();
  // separado de checkMedals(): necesita el epoch EXACTO del momento
  // evaluado. Dentro del bucle de recuperacion offline de syncClock(),
  // lastSeenEpoch YA vale el epoch final (no el simulado paso a paso);
  // usarlo ahi daria lugar a un dia mal identificado y premios erroneos
  void checkPerfectDayCycle(uint32_t epoch);  // "Toller Tag" v2: vigila el
                                                // valor mas bajo en CADA
                                                // minuto y detecta despertares
                                                // (seit 7.04: Grenze < 25 statt <= 10;
                                                // seit 7.05: auch nachts jede Minute, Albtraum entwertet)
  void checkFinalForm12h(uint32_t epoch);  // "Endform": mismo patron que
                                             // checkPerfectDay, autonoma
                                             // (notificacion+dex+save
                                             // incluidos), para que funcione
                                             // bien dentro del bucle offline
  void advanceWeekday();  // avanza al cruzar la medianoche (llamado desde tick/syncClock)
  void propagateMedalsToChain();  // TODAS las medallas: retroactivo a TODA la
                                    // cadena de formas anteriores
  void maybePoop(uint32_t epoch);  // bis zu 5 Haeufchen/Tag, je eines pro Fenster (6-11, 11-14, 14-17, 17-20, 20-21:45), nur wenn wach
  void tick();
  void hatch();
  void registerSpecies(int16_t dex);
  void save();
  void load();
  static uint8_t clamp100(int v) { return v < 0 ? 0 : (v > 100 ? 100 : v); }
};
