// Hangtár-lista beolvasása más rendszerből (például StationPlaylist): CSV/TSV, M3U/M3U8 és sima szöveges lista.
// Ez a rész csak a táblázat beolvasását, az oszlopok felismerését és az értékek értelmezését végzi (felület nélkül).
#pragma once

#include <QByteArray>
#include <QString>
#include <QStringList>
#include <QVector>

namespace listimp {

enum Field {
    None = 0, Path, Artist, Title, Album, Year, Category,
    CueIn, Intro, MixPoint, Duration, Bpm, Key, Energy, Vocal, LastPlayed, Genre,   // új mezők a végére (a mentett megfeleltetés számai)
    FieldCount
};
QString fieldName(int f);

struct Table {
    QStringList header;                 // fejléc (ha nincs, „1. oszlop”, „2. oszlop”…)
    QVector<QStringList> rows;
    bool hasHeader = false;
    QString format;                     // "csv" | "m3u" | "txt"
    QChar delimiter = ',';
    QString encoding;
};

// Fájl tartalmából. A kódolás: UTF-8, ha érvényes, különben az ANSI kódlap; a formátumot a tartalom és a név dönti el.
Table parse(const QByteArray &data, const QString &fileName);

// Az oszlopok automatikus megfeleltetése a fejléc nevei alapján (oszloponként egy Field).
QVector<int> autoMap(const Table &t);
// StationPlaylist-jellegű a fájl (Cue + Intro + Segue oszlop): az Intro a Cue-tól mért hossz.
bool looksLikeSpl(const Table &t);

struct Options {
    QVector<int> map;                   // oszloponként Field
    bool introFromCue = false;          // az Intro a Cue-tól számított hossz
    bool millis = false;                // az egyszerű számok ezredmásodpercek (különben másodpercek)
    QString pathFrom, pathTo;           // útvonal-előtag cseréje
};

struct Record {
    int row = 0;
    QString path;                       // a már átírt, helyi útvonal
    QString artist, title, album, category, genre;
    int year = 0;
    qint64 cueMs = -1, introMs = -1, mixMs = -1, durationMs = -1;   // −1 = nincs az adatban
    double bpm = 0;
    int key = 0, energy = 0, vocal = 0;
    qint64 lastPlayed = 0;              // unix mp
};

QVector<Record> records(const Table &t, const Options &o);

// Értelmezők (tesztelhetők): idő másodpercben vagy „m:ss(.t)”, „h:mm:ss”; −1 = nem értelmezhető/üres.
qint64 parseTimeMs(const QString &s, bool millis);
int parseEnergy(const QString &s);
int parseVocal(const QString &s);
qint64 parseDateTime(const QString &s);               // unix mp, 0 = nem értelmezhető; nap/hó/év sorrend, ISO is
QString mapPath(const QString &path, const QString &from, const QString &to);

} // namespace listimp
