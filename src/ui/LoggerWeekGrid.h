// Az adásrögzítés heti időrendje: 7 nap × 24 óra, kattintással vagy végighúzással kapcsolható órák.
#pragma once
#include <QWidget>
#include <array>
#include <functional>

class LoggerWeekGrid : public QWidget {
public:
    using Hours = std::array<bool, 168>;            // hétfő 0:00 = 0, vasárnap 23:00 = 167
    explicit LoggerWeekGrid(QWidget *parent = nullptr);
    const Hours &hours() const { return h_; }
    void setHours(const Hours &h);
    std::function<void()> changed;                  // minden módosítás után
    QSize sizeHint() const override;
    QSize minimumSizeHint() const override { return sizeHint(); }

protected:
    void paintEvent(QPaintEvent *) override;
    void mousePressEvent(QMouseEvent *e) override;
    void mouseMoveEvent(QMouseEvent *e) override;
    void mouseReleaseEvent(QMouseEvent *e) override;

private:
    int cellAt(const QPoint &p, int *dayLabel = nullptr) const;   // -1: nincs; dayLabel: a nap nevére kattintott
    QRect cellRect(int day, int hour) const;
    Hours h_{};
    int drag_ = -1;                                 // -1: nincs húzás; 0/1: erre állítja az érintett órákat
    static constexpr int kLabelW = 46, kCell = 24, kGap = 3, kHead = 18, kCountW = 58;
};
