// Beszéd automatikus felvétele: az adás hangját (a kimenő programot, benne a mikrofonnal) szegmensenként külön MP3 fájlba
// rögzíti egy mappába, de csak akkor, ha a kiválasztott feltétel teljesül (nincs zene, be van kapcsolva a mikrofon, vagy mindkettő),
// és csak amíg tényleg hang van (a csendet nem rögzíti). A felület szála adja át a hangot; a kódolás külön szálon fut.
#pragma once
#include <QDateTime>
#include <QString>
#include <condition_variable>
#include <deque>
#include <memory>
#include <mutex>
#include <thread>
#include <vector>

class TalkRecorder {
public:
    struct Config {
        bool enabled = false;
        bool onStop = true;                 // ha leáll a lejátszás (egyik lejátszó sem szól)
        bool onMic = true;                  // ha be van kapcsolva a mikrofon (F8, MIDI, gomb)
        QString source;                     // üres: a program kimenete; „in:” + eszköznév: hangkártya-bemenet („in:” az alapértelmezett)
        QString folder;
        int kbps = 128;
        int keepDays = 30;                  // 0: sosem töröl
    };
    TalkRecorder();
    ~TalkRecorder();
    void configure(const Config &c);
    const Config &config() const { return cfg_; }
    // 48 kHz sztereó darab; „gate”: a feltétel (zene/mikrofon) most teljesül-e. A felület szálán hívandó.
    // „startNow”: a feltétel most vált igazzá a mikrofonnal (F8), ekkor csendben is indul a felvétel.
    void feed(const float *stereo, int frames, bool gate, bool startNow = false);
    bool recording() const { return recording_; }
    QString currentFile() const;
    QString lastError() const;
    int segmentsToday() const { return segments_; }
    static QString defaultFolder();
    static QString fileNameFor(const QDateTime &t);        // „Beszed-2026-12-07-163512.mp3”
    // A csendküszöb (dBFS), a lecsengés és a legrövidebb megtartott felvétel (másodperc): tesztekhez is.
    static constexpr float kSilenceDb = -48.0f;
    static constexpr double kHangS = 4.0;                  // ennyi csend után zár le a felvétel
    static constexpr double kGateOffS = 1.5;               // ennyi ideig nem teljesülő feltétel után zár le
    static constexpr double kMinS = 2.0;                   // ennél rövidebb felvételt eldob
    static constexpr double kMaxS = 30 * 60.0;             // ennél hosszabb felvételt kettévág

private:
    struct Worker;
    std::shared_ptr<Worker> w_;
    Config cfg_;
    // felületi szál állapota
    bool recording_ = false;
    double sinceVoice_ = 0, sinceGate_ = 0, total_ = 0, voiced_ = 0;
    std::deque<std::vector<float>> preroll_;
    double prerollS_ = 0;
    int segments_ = 0;
    QString lastPath_;
};
