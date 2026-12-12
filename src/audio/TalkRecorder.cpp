#include "TalkRecorder.h"
#include "core/ErrorLog.h"
#include "audio/Decoder.h"
#include "db/Database.h"
#include "i18n.h"

#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QRegularExpression>
#include <QStandardPaths>
#include <lame/lame.h>
#include <algorithm>
#include <cmath>
#include <cstdio>

namespace {
struct Msg {
    enum Type { Open, Data, Close } type = Data;
    std::vector<float> pcm;
    QString path;
    bool discard = false;                   // Close: a felvétel túl rövid, a fájl törölendő
};
} // namespace

struct TalkRecorder::Worker {
    std::mutex m;
    std::condition_variable cv;
    std::deque<Msg> queue;
    bool quit = false;
    std::thread thread;
    QString current, error;
    int kbps = 128;
    int keepDays = 30;
    QString folder;

    // csak a munkaszál
    lame_t lame = nullptr;
    FILE *file = nullptr;
    QString path;
    std::vector<unsigned char> mp3;

    void setError(const QString &e)
    {
        std::lock_guard<std::mutex> lock(m);
        if (!e.isEmpty() && e != error) elog::error(QStringLiteral("Beszédfelvétel"), e);
        error = e;
    }

    void close(bool discard)
    {
        if (file) {
            if (lame) {
                const int n = lame_encode_flush(lame, mp3.data(), int(mp3.size()));
                if (n > 0) std::fwrite(mp3.data(), 1, size_t(n), file);
            }
            std::fclose(file);
            file = nullptr;
        }
        if (lame) {
            lame_close(lame);
            lame = nullptr;
        }
        if (discard && !path.isEmpty()) QFile::remove(path);
        path.clear();
        std::lock_guard<std::mutex> lock(m);
        current.clear();
    }

    void open(const QString &p)
    {
        QDir().mkpath(QFileInfo(p).absolutePath());
#ifdef Q_OS_WIN
        file = _wfopen(reinterpret_cast<const wchar_t *>(p.utf16()), L"wb");
#else
        file = std::fopen(QFile::encodeName(p).constData(), "wb");
#endif
        if (!file) {
            setError(TR("A fájl nem írható: %1").arg(p));
            return;
        }
        lame = lame_init();
        lame_set_in_samplerate(lame, eter::kRate);
        lame_set_out_samplerate(lame, eter::kRate);
        lame_set_num_channels(lame, 2);
        lame_set_mode(lame, JOINT_STEREO);
        lame_set_brate(lame, kbps);
        lame_set_quality(lame, 5);
        lame_set_bWriteVbrTag(lame, 0);
        if (lame_init_params(lame) < 0) {
            setError(TR("Az MP3 kódoló nem indítható."));
            close(true);
            return;
        }
        path = p;
        std::lock_guard<std::mutex> lock(m);
        current = p;
        error.clear();
    }

    void cleanup()
    {
        if (keepDays <= 0) return;
        static const QRegularExpression re(QStringLiteral("^Beszed-(\\d{4}-\\d{2}-\\d{2})-\\d{6}\\.mp3$"));
        const QDate limit = eter::now().date().addDays(-keepDays);
        for (const QFileInfo &fi : QDir(folder).entryInfoList({QStringLiteral("Beszed-*.mp3")}, QDir::Files)) {
            const auto mt = re.match(fi.fileName());
            if (!mt.hasMatch()) continue;                        // csak a saját fájljait törli
            const QDate d = QDate::fromString(mt.captured(1), Qt::ISODate);
            if (d.isValid() && d < limit) QFile::remove(fi.absoluteFilePath());
        }
    }

    void run()
    {
        for (;;) {
            Msg msg;
            {
                std::unique_lock<std::mutex> lock(m);
                cv.wait(lock, [&] { return quit || !queue.empty(); });
                if (queue.empty()) break;                        // kilépéskor előbb kiürül a sor
                msg = std::move(queue.front());
                queue.pop_front();
            }
            switch (msg.type) {
            case Msg::Open:
                close(false);
                open(msg.path);
                cleanup();
                break;
            case Msg::Close: close(msg.discard); break;
            case Msg::Data: {
                if (!file || !lame) break;
                const int frames = int(msg.pcm.size() / 2);
                const size_t need = size_t(1.25 * frames + 7200);
                if (mp3.size() < need) mp3.resize(need);
                const int n = lame_encode_buffer_interleaved_ieee_float(lame, msg.pcm.data(), frames, mp3.data(), int(mp3.size()));
                if (n > 0 && std::fwrite(mp3.data(), 1, size_t(n), file) != size_t(n)) setError(TR("Írási hiba (megtelt a lemez?)"));
                break;
            }
            }
        }
        close(false);
    }
};

TalkRecorder::TalkRecorder() : w_(std::make_shared<Worker>())
{
    w_->thread = std::thread([w = w_] { w->run(); });
}

TalkRecorder::~TalkRecorder()
{
    {
        std::lock_guard<std::mutex> lock(w_->m);
        if (recording_) w_->queue.push_back(Msg{Msg::Close, {}, {}, voiced_ < kMinS});
        w_->quit = true;
    }
    w_->cv.notify_all();
    if (w_->thread.joinable()) w_->thread.join();
}

void TalkRecorder::configure(const Config &c)
{
    cfg_ = c;
    cfg_.kbps = std::clamp(c.kbps, 32, 320);
    cfg_.keepDays = std::clamp(c.keepDays, 0, 3650);
    {
        std::lock_guard<std::mutex> lock(w_->m);
        w_->kbps = cfg_.kbps;
        w_->keepDays = cfg_.keepDays;
        w_->folder = cfg_.folder;
        if (!cfg_.enabled && recording_) {
            w_->queue.push_back(Msg{Msg::Close, {}, {}, voiced_ < kMinS});
            recording_ = false;
        }
    }
    w_->cv.notify_all();
    if (!cfg_.enabled) {
        preroll_.clear();
        prerollS_ = 0;
    }
}

QString TalkRecorder::currentFile() const
{
    std::lock_guard<std::mutex> lock(w_->m);
    return w_->current;
}

QString TalkRecorder::lastError() const
{
    std::lock_guard<std::mutex> lock(w_->m);
    return w_->error;
}

QString TalkRecorder::defaultFolder()
{
    QString music = QStandardPaths::writableLocation(QStandardPaths::MusicLocation);
    if (music.isEmpty()) music = QDir::homePath();
    return QDir(music).filePath(QStringLiteral("Eter-beszed"));
}

QString TalkRecorder::fileNameFor(const QDateTime &t)
{
    return QStringLiteral("Beszed-%1.mp3").arg(t.toString(QStringLiteral("yyyy-MM-dd-HHmmss")));
}

void TalkRecorder::feed(const float *stereo, int frames, bool gate, bool startNow)
{
    if (!cfg_.enabled || frames <= 0) return;
    const double secs = double(frames) / eter::kRate;
    double sum = 0;
    for (int i = 0; i < frames * 2; ++i) sum += double(stereo[i]) * stereo[i];
    const float db = sum > 0 ? 10.0f * std::log10(float(sum / (frames * 2))) : -120.0f;
    const bool voiced = db > kSilenceDb;
    std::vector<float> chunk(stereo, stereo + size_t(frames) * 2);

    if (!recording_) {
        // Visszatekintés: az utolsó fél másodperc is bekerül, hogy a mondat eleje ne vágódjon le.
        preroll_.push_back(chunk);
        prerollS_ += secs;
        while (prerollS_ > 0.5 && preroll_.size() > 1) {
            prerollS_ -= double(preroll_.front().size() / 2) / eter::kRate;
            preroll_.pop_front();
        }
        if (!(gate && (voiced || startNow))) return;
        const QString folder = cfg_.folder.isEmpty() ? defaultFolder() : cfg_.folder;
        QString path = QDir(folder).filePath(fileNameFor(eter::now()));
        // Ugyanabban a másodpercben induló második felvétel ne írja felül az elsőt.
        for (int n = 2; (path == lastPath_ || QFile::exists(path)) && n < 100; ++n)
            path = QDir(folder).filePath(fileNameFor(eter::now()).replace(QStringLiteral(".mp3"), QStringLiteral("-%1.mp3").arg(n)));
        lastPath_ = path;
        {
            std::lock_guard<std::mutex> lock(w_->m);
            w_->folder = folder;
            Msg open;
            open.type = Msg::Open;
            open.path = path;
            w_->queue.push_back(std::move(open));
            for (auto &p : preroll_) {
                Msg d;
                d.pcm = std::move(p);
                w_->queue.push_back(std::move(d));
            }
        }
        w_->cv.notify_all();
        preroll_.clear();
        prerollS_ = 0;
        recording_ = true;
        sinceVoice_ = sinceGate_ = 0;
        total_ = secs;
        voiced_ = voiced ? secs : 0;
        return;
    }

    {
        std::lock_guard<std::mutex> lock(w_->m);
        Msg d;
        d.pcm = std::move(chunk);
        w_->queue.push_back(std::move(d));
    }
    w_->cv.notify_all();
    total_ += secs;
    if (voiced) {
        voiced_ += secs;
        sinceVoice_ = 0;
    } else {
        sinceVoice_ += secs;
    }
    sinceGate_ = gate ? 0 : sinceGate_ + secs;
    if (sinceVoice_ >= kHangS || sinceGate_ >= kGateOffS || total_ >= kMaxS) {
        {
            std::lock_guard<std::mutex> lock(w_->m);
            w_->queue.push_back(Msg{Msg::Close, {}, {}, voiced_ < kMinS});
        }
        w_->cv.notify_all();
        if (voiced_ >= kMinS) ++segments_;
        recording_ = false;
    }
}
