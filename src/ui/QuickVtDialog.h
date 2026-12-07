// Gyors voice track (Eszközök → Gyors voice track…, Ctrl+R, a Playlist fejlécén a „● Voice track” gomb):
// mikrofonfelvétel adás közben, név megadása, visszahallgatás az előhallgatáson, majd mentés a hangtárba és
// beillesztés a playlistbe (a szóló elem után, a kijelölt sor után vagy a végére).
#pragma once
#include <QDialog>
#include <QElapsedTimer>
#include <vector>

class Database;
class QButtonGroup;
class QLabel;
class QLineEdit;
class QPushButton;
class QRadioButton;
class QTimer;
class MeterWidget;
namespace eter { class Engine; }

class QuickVtDialog : public QDialog {
    Q_OBJECT
public:
    enum Place { AfterOnAir = 0, AfterSelected = 1, AtEnd = 2, LibraryOnly = 3 };

    QuickVtDialog(Database *db, eter::Engine *engine, bool hasSelection, QWidget *parent = nullptr);
    ~QuickVtDialog() override;

    void setHasSelection(bool on);    // a „kijelölt sor után” csak kijelölt sornál választható
    // Tesztekhez
    void startRecordingForTest() { toggleRecord(); }
    void stopRecordingForTest() { toggleRecord(); }
    void setPlaceForTest(Place p);
    void saveForTest() { save(); }
    QString statusForTest() const;

signals:
    // A hangtárba mentett elem; a főablak illeszti be a playlistbe.
    void saved(int itemId, int place);

protected:
    void closeEvent(QCloseEvent *e) override;
    void reject() override;

private:
    void toggleRecord();
    void togglePlayback();
    void save();
    void discard();
    void updateUi();
    void stopPlayback();

    Database *db_;
    eter::Engine *engine_;
    QLineEdit *name_;
    QPushButton *record_, *play_, *retake_, *save_;
    QLabel *time_, *status_;
    MeterWidget *meter_;
    QRadioButton *placeBtn_[4];
    QButtonGroup *place_;
    class QCheckBox *deleteAfter_ = nullptr;
    QTimer *tick_;
    QElapsedTimer clock_;
    bool recording_ = false, playing_ = false;
    std::vector<float> take_;         // a levágott felvétel (mono, 48 kHz)
    QString takePath_;                // ideiglenes WAV a visszahallgatáshoz és a mentéshez
};
