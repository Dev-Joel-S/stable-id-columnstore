// kern.c: der Kern des Konzepts auf einer Seite, mit Selbsttest.
//
// Eine Tabelle, einmal geschrieben. Zeilensicht und Spaltensicht lesen dieselben Daten.
//   Spalte      = nur feste IDs (ändern sich nie)
//   Dictionary  = ID -> Wert, dazu ein Zähler pro ID (wie oft kommt der Wert vor)
//   Rang-Tabelle= ID <-> Sortierposition, klein (so groß wie die Zahl der Werte), wird bei Bedarf neu gebaut
//   Ringpuffer  = die letzten RING Zeilen als fertige Zeilen, nur für schnelles Zeilenlesen
//
// Bauen: gcc -O2 -Wall -o kern kern.c && ./kern

#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <string.h>
#include <assert.h>

#define NCOL    2          // Anzahl Spalten
#define MAXROWS 100000
#define MAXID   65536      // maximal verschiedene Werte pro Spalte
#define HBITS   17
#define HSIZE   (1u << HBITS)
#define RING    64         // letzte Zeilen, die zusätzlich als Zeile vorliegen

typedef struct {
    int32_t  wert[MAXID];       // Dictionary: ID -> Wert
    int64_t  zaehler[MAXID];    // ID -> Anzahl Vorkommen (Gewicht)
    uint32_t rang[MAXID];       // ID -> Position in der Sortierung
    uint32_t sortiert[MAXID];   // Position -> ID
    uint32_t hash[HSIZE];       // Wert -> ID+1 (0 = leer), nur fürs Schreiben
    uint32_t n_ids;
    int      rang_ok;           // 0 = Rang-Tabelle muss neu gebaut werden
    int64_t  summe, qsumme, anzahl;  // laufende Statistik, wird beim Schreiben mitgeführt
} Spalte;

static Spalte   sp[NCOL];
static uint32_t ids[NCOL][MAXROWS];  // die Spalten selbst: nur IDs
static uint8_t  geloescht[MAXROWS];
static int32_t  ring[RING][NCOL];
static uint32_t n;                   // Zeilen insgesamt

// Schreiben: Wert -> feste ID. Neue Werte bekommen einfach die nächste Nummer.
static uint32_t hole_id(Spalte *s, int32_t v) {
    uint32_t h = ((uint32_t)v * 2654435761u) >> (32 - HBITS);
    while (s->hash[h]) {
        uint32_t id = s->hash[h] - 1;
        if (s->wert[id] == v) return id;
        h = (h + 1) & (HSIZE - 1);
    }
    uint32_t id = s->n_ids++;
    assert(id < MAXID);
    s->wert[id] = v;
    s->hash[h] = id + 1;
    s->rang_ok = 0;                  // Reihenfolge ist veraltet, IDs bleiben aber gültig
    return id;
}

static void zaehle(Spalte *s, uint32_t id, int gewicht) {
    int32_t v = s->wert[id];
    s->zaehler[id] += gewicht;
    s->summe  += (int64_t)gewicht * v;
    s->qsumme += (int64_t)gewicht * v * v;
    s->anzahl += gewicht;
}

static void einfuegen(const int32_t *zeile) {
    for (int c = 0; c < NCOL; c++) {
        uint32_t id = hole_id(&sp[c], zeile[c]);
        ids[c][n] = id;              // 1. Spalte: ID anhängen
        zaehle(&sp[c], id, +1);      // 2. Zähler und Summen mitführen
        ring[n % RING][c] = zeile[c];// 3. Zeile für schnelles Zeilenlesen
    }
    n++;                             // nichts wird umgeschrieben, kein Merge
}

static void loeschen(uint32_t z) {
    for (int c = 0; c < NCOL; c++) zaehle(&sp[c], ids[c][z], -1);
    geloescht[z] = 1;
}

static void aendern(uint32_t z, int c, int32_t neu) {
    zaehle(&sp[c], ids[c][z], -1);
    uint32_t id = hole_id(&sp[c], neu);
    ids[c][z] = id;
    zaehle(&sp[c], id, +1);
    if (z + RING >= n) ring[z % RING][c] = neu;   // Zeile noch im Ringpuffer
}

// Zeilensicht: heiße Zeile aus dem Ringpuffer, alte Zeile über ID und Dictionary.
static void zeile_lesen(uint32_t z, int32_t *aus) {
    if (z + RING >= n) { memcpy(aus, ring[z % RING], sizeof(int32_t) * NCOL); return; }
    for (int c = 0; c < NCOL; c++) aus[c] = sp[c].wert[ids[c][z]];
}

// Rang-Tabelle bauen: sortiert nur die Werte, nicht die Zeilen.
static const int32_t *cmp_w;
static int cmp(const void *a, const void *b) {
    int32_t x = cmp_w[*(const uint32_t *)a], y = cmp_w[*(const uint32_t *)b];
    return (x > y) - (x < y);
}
static void rang_bauen(Spalte *s) {
    if (s->rang_ok) return;
    for (uint32_t i = 0; i < s->n_ids; i++) s->sortiert[i] = i;
    cmp_w = s->wert;
    qsort(s->sortiert, s->n_ids, sizeof(uint32_t), cmp);
    for (uint32_t p = 0; p < s->n_ids; p++) s->rang[s->sortiert[p]] = p;
    s->rang_ok = 1;
}

// Spaltensicht, Statistik ohne die Spalte zu lesen.
static double mittel(int c)   { return (double)sp[c].summe / sp[c].anzahl; }
static double varianz(int c)  { double m = mittel(c); return (double)sp[c].qsumme / sp[c].anzahl - m * m; }
static int32_t minimum(int c) {
    rang_bauen(&sp[c]);
    for (uint32_t p = 0; p < sp[c].n_ids; p++) if (sp[c].zaehler[sp[c].sortiert[p]] > 0) return sp[c].wert[sp[c].sortiert[p]];
    return 0;
}
static int32_t maximum(int c) {
    rang_bauen(&sp[c]);
    for (uint32_t p = sp[c].n_ids; p-- > 0;) if (sp[c].zaehler[sp[c].sortiert[p]] > 0) return sp[c].wert[sp[c].sortiert[p]];
    return 0;
}
static int32_t median(int c) {       // unterer Median, läuft über Werte statt Zeilen
    rang_bauen(&sp[c]);
    int64_t ziel = (sp[c].anzahl + 1) / 2, acc = 0;
    for (uint32_t p = 0; p < sp[c].n_ids; p++) {
        acc += sp[c].zaehler[sp[c].sortiert[p]];
        if (acc >= ziel) return sp[c].wert[sp[c].sortiert[p]];
    }
    return 0;
}

// Spaltensicht, Bereichsfilter über die Spalte: ein Vergleich pro Zelle über den Rang.
static int64_t bereich_zaehlen(int c, int32_t lo, int32_t hi) {
    Spalte *s = &sp[c];
    rang_bauen(s);
    uint32_t plo = 0, phi = 0;       // Rang-Intervall [plo, phi) der Werte in [lo, hi]
    while (plo < s->n_ids && s->wert[s->sortiert[plo]] < lo) plo++;
    phi = plo;
    while (phi < s->n_ids && s->wert[s->sortiert[phi]] <= hi) phi++;
    int64_t t = 0;
    for (uint32_t z = 0; z < n; z++) {
        uint32_t r = s->rang[ids[c][z]];
        t += (!geloescht[z]) & ((uint32_t)(r - plo) < (uint32_t)(phi - plo));
    }
    return t;
}

// ---- Selbsttest gegen eine Brute-Force-Rechnung ----
static int32_t ref[MAXROWS][NCOL];
static int cmpi(const void *a, const void *b) { int32_t x = *(const int32_t *)a, y = *(const int32_t *)b; return (x > y) - (x < y); }

static void pruefe(const char *wo) {
    for (int c = 0; c < NCOL; c++) {
        static int32_t v[MAXROWS];
        int64_t m = 0, s = 0, q = 0;
        for (uint32_t z = 0; z < n; z++) if (!geloescht[z]) { v[m++] = ref[z][c]; s += ref[z][c]; q += (int64_t)ref[z][c] * ref[z][c]; }
        qsort(v, m, sizeof(int32_t), cmpi);
        assert(sp[c].summe == s && sp[c].qsumme == q && sp[c].anzahl == m);
        assert(minimum(c) == v[0] && maximum(c) == v[m - 1] && median(c) == v[(m + 1) / 2 - 1]);
        int64_t b = 0; for (int64_t i = 0; i < m; i++) b += (v[i] >= 20 && v[i] <= 60);
        assert(bereich_zaehlen(c, 20, 60) == b);
    }
    printf("ok: %s\n", wo);
}

int main(void) {
    srand(1);
    for (int i = 0; i < 5000; i++) {
        int32_t z[NCOL];
        for (int c = 0; c < NCOL; c++) z[c] = ref[n][c] = (rand() % 50) * 2;   // gerade Werte 0..98
        einfuegen(z);
    }
    pruefe("5000 Zeilen eingefügt");

    uint32_t id50 = hole_id(&sp[0], 50);                // feste ID des Werts 50 merken
    for (int i = 0; i < 500; i++) {                      // neue Werte dazwischen (ungerade)
        int32_t z[NCOL];
        for (int c = 0; c < NCOL; c++) z[c] = ref[n][c] = (rand() % 50) * 2 + 1;
        einfuegen(z);
    }
    assert(hole_id(&sp[0], 50) == id50);                // ID blieb gleich, nichts wurde neu nummeriert
    pruefe("500 neue Werte dazwischen, IDs stabil");

    for (int i = 0; i < 300; i++) { uint32_t z = rand() % n; if (!geloescht[z]) { loeschen(z); } }
    for (int i = 0; i < 300; i++) {
        uint32_t z = rand() % n; int c = rand() % NCOL; int32_t v = rand() % 100;
        if (!geloescht[z]) { aendern(z, c, v); ref[z][c] = v; }
    }
    pruefe("Delete und Update exakt");

    for (uint32_t z = 0; z < n; z++) {                   // Zeilensicht gegen Referenz
        if (geloescht[z]) continue;
        int32_t r[NCOL]; zeile_lesen(z, r);
        for (int c = 0; c < NCOL; c++) assert(r[c] == ref[z][c]);
    }
    printf("ok: alle Zeilen lesen (Ringpuffer und Dictionary)\n");
    printf("Spalte 0: Mittel %.2f, Varianz %.2f, Median %d, Min %d, Max %d\n",
           mittel(0), varianz(0), median(0), minimum(0), maximum(0));
    return 0;
}
