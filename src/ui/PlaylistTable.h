// A playlist táblázata: sorok áthúzása, valamint ejtés a hangtárból és a fájlkezelőből.
#pragma once
#include <QTableWidget>

class PlaylistTable : public QTableWidget {
    Q_OBJECT
public:
    explicit PlaylistTable(QWidget *parent = nullptr);
    // A törlés és a „vissza az adásban lévőhöz” billentyűje (Beállítások → Gyorsbillentyűk; alap: Del, Home).
    void setKeys(const QString &deleteKey, const QString &homeKey)
    {
        deleteKey_ = deleteKey;
        homeKey_ = homeKey;
    }

signals:
    void rowMoved(int from, int to);                       // `to`: beszúrási hely a mozgatás előtti számozásban
    void itemsDropped(const QVector<int> &itemIds, int at);
    void pathsDropped(const QStringList &paths, int at);
    void deletePressed();
    void shiftDeletePressed();
    void homePressed();                                    // Home: vissza az adásban lévő elemhez (ha van, aki kezeli)
    void escapePressed();                                  // Esc: a kijelölés megszüntetése (ha van, aki kezeli)
    void selectAllPressed();                               // Ctrl+A: a várakozó sorok kijelölése (ha van, aki kezeli)
    void spacePressed();
    void copyPressed();                                    // Ctrl+C / Ctrl+X / Ctrl+V (ha van, aki kezeli)
    void cutPressed();
    void pastePressed();
    void viewGeometryChanged();                            // görgetés, átméretezés: a ráhelyezett elemek igazítása

protected:
    void startDrag(Qt::DropActions) override;
    void dragEnterEvent(QDragEnterEvent *) override;
    void dragMoveEvent(QDragMoveEvent *) override;
    void dragLeaveEvent(QDragLeaveEvent *) override;
    void dropEvent(QDropEvent *) override;
    void paintEvent(QPaintEvent *) override;
    void keyPressEvent(QKeyEvent *) override;
    void resizeEvent(QResizeEvent *) override;
    void scrollContentsBy(int dx, int dy) override;
    void updateGeometries() override;

private:
    bool accepts(const QMimeData *mime) const;
    int insertionRow(const QPoint &pos) const;
    int dropRow_ = -1;
    QString deleteKey_ = QStringLiteral("Del"), homeKey_ = QStringLiteral("Home");
};
