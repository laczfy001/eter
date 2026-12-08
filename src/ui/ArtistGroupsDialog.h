// Előadócsoportok (Ütemező → Előadók elválasztói → Előadócsoportok…): a zenekar és a tagjai szólóban egy előadónak
// számítanak az elválasztásnál („Előadó újra”). Soronként egy csoport, a nevek „;”-vel elválasztva. A MusicBrainz
// javaslata a kurzor sorának első nevéhez keresi a tagokat (csak a gomb megnyomására küld kérést).
#pragma once
#include <QDialog>
#include <QNetworkAccessManager>
#include <QPointer>

class Database;
class QLabel;
class QNetworkReply;
class QPlainTextEdit;
class QPushButton;

class ArtistGroupsDialog : public QDialog {
    Q_OBJECT
public:
    explicit ArtistGroupsDialog(Database *db, QWidget *parent = nullptr);

    // A MusicBrainz „artist” keresésének válaszából az első, elég jó találat azonosítója (üres: nincs).
    static QString pickArtistId(const QByteArray &json, const QString &name);
    // Az előadó lekérdezéséből („inc=artist-rels”) a zenekar-tagsági kapcsolatok nevei (a tagok vagy a zenekarok).
    static QStringList memberNames(const QByteArray &json);
    // Tesztekhez
    void setTextForTest(const QString &t);
    QString textForTest() const;
    void suggestForTest() { suggest(); }
    QString statusForTest() const;

private:
    void suggest();
    void get(const QString &path, const std::function<void(const QByteArray &)> &then);
    void addNames(int line, const QStringList &names);
    void updateInfo();
    void save();

    Database *db_;
    QPlainTextEdit *edit_;
    QLabel *info_, *status_;
    QPushButton *suggest_;
    QNetworkAccessManager nam_;
    QPointer<QNetworkReply> reply_;
    int line_ = 0;
};
