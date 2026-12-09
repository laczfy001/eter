// Indítóképernyő: a program indulása közben mutatja, melyik lépés tart, és mennyi ideig tartottak az eddigiek.
// A lépések végét az elog::startupMark() jelzi (ugyanazok a lépések, amelyek a hibanaplóba is bekerülnek).
#pragma once
#include <QElapsedTimer>
#include <QWidget>

class Splash : public QWidget {
public:
    // Megjeleníti (a főablak elkészültéig, utána magától bezárul). dbName: az adatbázis fájlneve a láblécben.
    static void start(const QString &dbName);
    static void finish();           // bezárás előbb (például hibaüzenet előtt)
    static void pump();             // frissítés és életjel a blokkoló indulási lépések alatt

protected:
    void paintEvent(QPaintEvent *) override;

private:
    explicit Splash(const QString &dbName);
    static void onMark(const char *step);
    void mark(const char *step);

    QString dbName_;
    QElapsedTimer clock_;
    qint64 stepStart_ = 0;
    int current_ = 0;                 // a folyamatban lévő lépés
    qint64 took_[8] = {};             // a kész lépések ideje (ms)
};
