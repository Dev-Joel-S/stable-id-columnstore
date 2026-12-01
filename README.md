# Spaltenspeicher mit stabilen IDs

Ein Konzept für einen Spaltenspeicher wie SAP HANA, der Zeilen und Spalten aus **einer** Tabelle bedient, **einmal** schreibt und **keinen Delta-Merge** braucht. Dieses Repository enthält Benchmark-Prototypen in C, keine fertige Datenbank.

## Idee in kurz

HANA kopiert Daten vom Delta ins Main, weil die ID eines Werts sein **Rang** ist. Kommt ein neuer Wert dazwischen, ändern sich viele IDs und die Spalte wird neu geschrieben.

Hier sind zwei Dinge getrennt:

1. **Identität und Ordnung.** Jeder Wert bekommt eine feste ID, die sich nie ändert. Die Reihenfolge steht in einer kleinen Rang-Tabelle, so groß wie die Zahl der verschiedenen Werte. Zellen in der Spalte werden nie umgeschrieben.
2. **Zähler pro Dictionary-Eintrag.** Jeder Eintrag zählt seine Vorkommen, dazu laufen Summe, Quadratsumme und Anzahl mit. Einfügen ist +1, Löschen ist -1, Update ist beides. Daraus kommen SUM, AVG, Varianz, MIN, MAX und Median exakt, ohne die Spalte zu lesen.

Für schnelles Lesen frischer Zeilen liegen die letzten 64k Zeilen zusätzlich als Zeilen in einem Ringpuffer. Ist er voll, wird die älteste Zeile überschrieben, es wird nichts verschoben oder gemergt.

Bereichsfilter: Die IDs aus dem ersten Laden liegen in Wertereihenfolge, ein Bereich ist also ein Intervallvergleich wie bei HANA. Zeilen mit später hinzugekommenen IDs stehen in einer kleinen Liste und werden einzeln geprüft.

## Messungen

Alle Zahlen gegen einen **eigenen Nachbau** von HANAs Verfahren (Zeilen-Delta, Delta-Dictionary, sortiertes Merge mit Neukodierung), nicht gegen die echte HANA. Einkernig, 2 Kerne und 7 GB RAM, gcc -O3 -march=native.

| Messung | HANA-Nachbau | Stabile IDs |
|---|---|---|
| Schreiben, 8 Spalten, 20 Mio. Zeilen (k.c) | 291 ms | 136 ms |
| Schreiben, 16 Spalten, 4 Mio. Zeilen (g.c) | 495 ms | 199 ms |
| Schreiben, 4 Spalten, 100 Mio. Zeilen (g.c) | 357 ms | 40 ms |
| Statistik, alle Aggregate (k.c) | 585 ms | 2,2 ms |
| Frische Zeile lesen (k.c) | 7 ns | 7 ns |
| Alte Zeile lesen (k.c) | 158 ns | 156 ns |
| Bereichsfilter, 6 Läufe (m.c) | 7,2 bis 8,9 ms | 7,2 bis 9,1 ms |

Der Bereichsfilter liegt im Messrauschen, es gibt keinen stabilen Unterschied.

## Grenzen, bitte lesen

- Verglichen wird gegen ein Modell von HANA, nicht gegen die echte HANA und nicht gegen DuckDB oder ClickHouse.
- Nicht gebaut: Persistenz mit Log, Transaktionen, Nebenläufigkeit, Updates auf Zeilen im Ringpuffer, Neukodierung bei langer Liste neuer IDs, Primärschlüssel-Suche per Hash.
- Persistenz und Transaktionen kosten bei echten Systemen Schreibzeit, die hier fehlt. Der Schreibvorteil ist deshalb eine Obergrenze.
- Dateigröße ist nicht gemessen.
- Getestet mit etwa 110 000 verschiedenen Werten. Bei Spalten, in denen fast jeder Wert nur einmal vorkommt, werden MIN, MAX, Median und der Bereichsfilter schlechter. SUM, AVG und Varianz bleiben konstant, weil sie beim Schreiben mitlaufen.
- Eine Kopie kann Zeilen- und Spaltenzugriff nicht gleichzeitig optimal bedienen (Untergrenze über Cache-Zeilen). Deshalb liegt das heiße Fenster doppelt vor.

## Verwandte Arbeiten

- Binnig et al., Dictionary-based Order-preserving String Compression for Main Memory Column Stores (SIGMOD 2009), Codes bleiben beim Einfügen stabil über freigehaltene Abstände
- Hentschel et al., Column Sketches (SIGMOD 2018)
- Liu et al., Mostly Order Preserving Dictionaries (ICDE 2019)
- Budiu et al., DBSP (VLDB 2023), Z-Mengen und inkrementelle Berechnung
- Sadoghi et al., L-Store (arXiv 1601.04084), eine Kopie ohne Main und Delta
- Teilweise Merges in HANA (Partial Merge Patente)

Eine gründliche Neuheitsprüfung steht aus. Ich habe keine Arbeit gefunden, die genau diese Kombination macht, das beweist aber nicht, dass es keine gibt.

## Dateien

| Datei | Inhalt |
|---|---|
| src/kern.c | Der Kern auf einer Seite mit Kommentaren und Selbsttest, hier anfangen |
| src/c.c | Zeilen- gegen Spaltenlayout, rohe Zugriffszeiten |
| src/d.c | PAX-Blockgrößen |
| src/e.c | Eine Spalte: Schreiben, Bereich, Summe |
| src/g.c | 16 Spalten, Schreiben, faires HANA-Modell |
| src/h2.c | Ganze Zeile lesen, heiß und alt |
| src/j.c | Zähler: SUM, AVG, VAR, MIN, MAX, Median, Delete, Update |
| src/k.c | Integrierter Prototyp |
| src/m.c | Bereichsfilter in mehreren Varianten |

## Bauen

```
gcc -O3 -march=native -o k src/k.c && ./k
```
