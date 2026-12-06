// Hangtár importálása listából (CSV, TXT, M3U): előnézet, oszlop-megfeleltetés, időformátum, útvonal-csere.
// Az ablak csak a beállításokat gyűjti; a fájlok beolvasását és az adatok hangtárba írását a LibraryPanel végzi.
#pragma once

#include "core/ListImport.h"

#include <QDialog>

class Database;
class QCheckBox;
class QComboBox;
class QLabel;
class QLineEdit;
class QPushButton;
class QTableWidget;

class ListImportDialog : public QDialog {
    Q_OBJECT
public:
    ListImportDialog(Database *db, QWidget *parent);
    void browseForList();                           // a fájlválasztó megnyitása
    bool load(const QString &path);                 // a megadott lista beolvasása (előnézet); hamis, ha nem olvasható
    void setPathMap(const QString &from, const QString &to);   // fejlesztői ellenőrzéshez
    listimp::Options options() const;
    listimp::Table table() const { return table_; }
    bool updateExisting() const;

signals:
    void importRequested(const QVector<listimp::Record> &records, bool updateExisting);

private:
    void rebuildPreview();
    void refreshInfo();
    void saveSettings() const;
    void loadSettings();
    QString key() const;

    Database *db_;
    listimp::Table table_;
    QString file_;
    QLineEdit *fileEdit_, *from_, *to_;
    QComboBox *unit_, *existing_;
    QCheckBox *introRel_;
    QTableWidget *preview_;
    QLabel *info_, *hint_;
    QPushButton *go_;
    QVector<QComboBox *> maps_;
};
