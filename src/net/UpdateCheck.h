#pragma once
#include <QDateTime>
#include <QObject>
#include <QString>
#include <QStringList>

class QNetworkAccessManager;
class QTimer;

// Frissítés-kezelő (Beállítások → Általános és hang → Frissítések): indítás után és a beállított időközönként (óránként,
// naponta vagy hetente) lekérdezi a legfrissebb kiadást az eter.co.hu weboldaláról (latest.json; tartalék: a GitHub), és ha az újabb a futó verziónál, jelez. Nem tölt le és nem telepít semmit: a
// letöltés a kiadás oldalán, a böngészőben történik. A beállítások gépenként (QSettings „update/…”).
class UpdateCheck : public QObject {
    Q_OBJECT
public:
    struct Release {
        QString version;             // „0.41.3” (a címke „v” nélkül)
        QString name, notes, url;    // a kiadás címe, leírása (Markdown) és oldala
        QDateTime published;
        QStringList assets;          // a letölthető fájlok neve
        bool prerelease = false;
    };

    explicit UpdateCheck(QObject *parent = nullptr);

    static bool enabled();
    static void setEnabled(bool on);
    static bool includePrereleases();
    static void setIncludePrereleases(bool on);
    static QString skippedVersion();
    static void setSkippedVersion(const QString &v);
    static QDateTime lastCheck();
    // Milyen időközönként keres (Beállítások): „hourly” óránként, „daily” naponta (alap), „weekly” hetente.
    static QString interval();
    static void setInterval(const QString &v);
    static qint64 intervalSecs();
    // a > b? (pontokkal tagolt számok; „0.41.10” > „0.41.9”)
    static bool newer(const QString &a, const QString &b);

    void start();                    // ütemezés: 30 mp múlva, utána óránként nézi, eltelt-e egy nap
    void checkNow(bool manual);      // először a weboldal kiadás-fájlja (eter.co.hu/latest.json), ha az nem elérhető, a GitHub. manual: a „Keresés most” gomb (akkor is, ha ki van kapcsolva)
    bool hasUpdate() const { return has_; }
    Release latest() const { return latest_; }

signals:
    void updateAvailable(const UpdateCheck::Release &r);   // újabb verzió (és nem rejtették el)
    void checked(bool ok, const QString &message);         // minden lekérdezés után (a beállítások lapjának)

private:
    QNetworkAccessManager *net_ = nullptr;
    QTimer *timer_ = nullptr;
    void fetch(const QStringList &urls, int index, bool manual);
    bool busy_ = false, has_ = false;
    Release latest_;
};
