// Első beállítás varázsló: új telepítéskor (üres hangtár, még nem futott varázsló) magától jelenik meg, később az
// Eszközök → Első beállítás varázsló… menüből, illetve a Beállítások → Általános és hang lapról indítható.
// Lépések: üdvözlés (nyelv, színséma, betűméret), lejátszók (2 vagy 3), hang (kimenetek, mikrofon-lehalkítás),
// hangtár (mappák, alap kategóriák), stream és adásrögzítés, összefoglaló. Minden lépés kihagyható; a varázsló csak
// a meglévő beállításokat írja, ugyanazokat, mint a Beállítások ablak.
#pragma once
#include <QDialog>
#include <QStringList>

class Database;
class MainWindow;
class QLabel;
class QStackedWidget;
class QPushButton;

class FirstStartWizard : public QDialog {
    Q_OBJECT
public:
    FirstStartWizard(MainWindow *main, Database *db, QWidget *parent = nullptr);

    // A varázsló választásai (a nyelvváltáskor újraépülő oldalak ezekből töltődnek vissza).
    struct State {
        QString language, scheme;
        int fontPx = 13;
        int players = 3;
        QString routes[4];          // A, B, C, előhallgatás (eszköznév, üres: alapértelmezett)
        bool duck = true;
        double duckDb = -12;
        QStringList folders;
        bool defaultCategories = true;
        bool openStream = false;
        bool loggerOn = false, loggerForever = false;
        int loggerDays = 30;
    };
    State state() const { return st_; }
    void setStateForTest(const State &s)
    {
        st_ = s;
        build();
    }
    QString summaryForTest() const { return summary(); }
    void finishForTest() { finish(); }
    int stepForTest() const { return step_; }
    void goForTest(int step) { goTo(step); }
    static bool shouldRunAtStart(Database *db);   // új telepítés: még nem futott, és üres a hangtár

private:
    void build();
    void goTo(int step);
    void finish();
    QString summary() const;
    QList<QPair<QString, QString>> summaryRows() const;
    void fillSummary();
    QWidget *pageWelcome();
    QWidget *pagePlayers();
    QWidget *pageAudio();
    QWidget *pageLibrary();
    QWidget *pageStream();
    QWidget *pageDone();

    MainWindow *main_;
    Database *db_;
    State st_, initial_;
    int step_ = 0;
    QStackedWidget *stack_ = nullptr;
    QList<QLabel *> stepLabels_;
    QPushButton *back_ = nullptr, *skip_ = nullptr, *next_ = nullptr;
    class QFormLayout *summaryForm_ = nullptr;
};
