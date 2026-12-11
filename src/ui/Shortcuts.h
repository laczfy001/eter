// Testreszabható gyorsbillentyűk (Beállítások → Gyorsbillentyűk): a műveletek listája, az alapértelmezett és a
// beállított billentyűk, az ütközés-ellenőrzés, az exportálás és az importálás.
//
// A billentyű szöveges formában tárolódik: QKeySequence::PortableText (például „Ctrl+P”, „F8”, „1”), vagy a három
// egyedülálló jobb oldali módosító egyike („RightCtrl”, „RightShift”, „RightAlt”; csak az ezt engedő műveleteknél).
// Üres szöveg: a műveletnek nincs billentyűje. A beállítás QSettings-ben: „shortcuts/<azonosító>”; a mikrofon és a
// távoli letiltás a régi helyén marad („mic/key”, „remotectl/killKey”), így a korábbi beállítás megmarad.
#pragma once

#include <QObject>
#include <QString>
#include <QVector>

class QKeyEvent;

class Shortcuts : public QObject {
    Q_OBJECT
public:
    enum Flag {
        SoloModifier = 1,   // egyedülálló jobb oldali módosító is lehet (Következő, Mikrofon)
        Required = 2,       // nem hagyható billentyű nélkül (a zárolt műsorvezetői nézet kijárata)
        Emergency = 4,      // vészbillentyű: egy másik vészbillentyűvel közös lehet (műsorvezetői kijárat, távoli letiltás)
    };
    struct Def {
        QString id;
        QString group;     // lefordított csoportnév
        QString label;     // lefordított műveletnév
        QString def;       // alapértelmezett billentyű
        int flags = 0;
    };

    static Shortcuts &instance();
    static QVector<Def> defs();                  // minden művelet (a felirat az aktuális nyelven)
    static Def def(const QString &id);

    QString key(const QString &id) const;        // a beállított, vagy ha nincs beállítva, az alapértelmezett
    bool isDefault(const QString &id) const;
    void setKey(const QString &id, const QString &key);
    void reset(const QString &id);
    void resetAll();
    // Melyik másik művelet használja ezt a billentyűt (üres: egyik sem); a vészbillentyűk egymással közösek lehetnek.
    QString conflict(const QString &id, const QString &key) const;

    static QString normalize(const QString &key);                    // egységes alak („ctrl+p” → „Ctrl+P”)
    static QString display(const QString &key);                      // a felületen (lefordítva, „Jobb Ctrl”)
    static bool isSolo(const QString &key);
    static bool matches(const QKeyEvent *e, const QString &key);     // lenyomás/felengedés a billentyűre
    static QString fromEvent(const QKeyEvent *e);                    // rögzítéskor: a lenyomott kombináció (üres: csak módosító)

    bool exportTo(const QString &path, QString *error) const;
    bool importFrom(const QString &path, QString *error);

signals:
    void changed();

private:
    Shortcuts() = default;
    static QString settingsKey(const QString &id);
};
