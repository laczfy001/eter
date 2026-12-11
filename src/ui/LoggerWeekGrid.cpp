#include "LoggerWeekGrid.h"
#include "Theme.h"
#include "i18n.h"
#include <QMouseEvent>
#include <QPainter>

namespace {
const char *kShort[7] = {"H", "K", "Sze", "Cs", "P", "Szo", "V"};
const char *kLong[7] = {"Hétfő", "Kedd", "Szerda", "Csütörtök", "Péntek", "Szombat", "Vasárnap"};
}

LoggerWeekGrid::LoggerWeekGrid(QWidget *parent) : QWidget(parent)
{
    setMouseTracking(true);
    setSizePolicy(QSizePolicy::Fixed, QSizePolicy::Fixed);
}

void LoggerWeekGrid::setHours(const Hours &h)
{
    h_ = h;
    update();
}

QSize LoggerWeekGrid::sizeHint() const
{
    return {kLabelW + 24 * (kCell + kGap) + kCountW, kHead + 7 * (kCell + kGap)};
}

QRect LoggerWeekGrid::cellRect(int day, int hour) const
{
    return {kLabelW + hour * (kCell + kGap), kHead + day * (kCell + kGap), kCell, kCell};
}

int LoggerWeekGrid::cellAt(const QPoint &p, int *dayLabel) const
{
    if (dayLabel) *dayLabel = -1;
    const int day = (p.y() - kHead) / (kCell + kGap);
    if (p.y() < kHead || day < 0 || day > 6) return -1;
    if (p.x() < kLabelW) {
        if (dayLabel) *dayLabel = day;
        return -1;
    }
    const int hour = (p.x() - kLabelW) / (kCell + kGap);
    if (hour < 0 || hour > 23) return -1;
    return day * 24 + hour;
}

void LoggerWeekGrid::paintEvent(QPaintEvent *)
{
    QPainter p(this);
    p.setRenderHint(QPainter::Antialiasing, true);
    QFont f = font();
    f.setPixelSize(11);
    p.setFont(f);
    p.setPen(theme::c("#9aa3af"));
    for (int hr = 0; hr < 24; hr += 3)
        p.drawText(QRect(kLabelW + hr * (kCell + kGap), 0, 40, kHead - 3), Qt::AlignLeft | Qt::AlignBottom,
                   QStringLiteral("%1").arg(hr, 2, 10, QLatin1Char('0')));
    const QPoint mouse = mapFromGlobal(QCursor::pos());
    const int hover = underMouse() ? cellAt(mouse) : -1;
    for (int d = 0; d < 7; ++d) {
        QFont bf = font();
        bf.setPixelSize(13);
        bf.setBold(true);
        p.setFont(bf);
        p.setPen(theme::c("#c9ced6"));
        p.drawText(QRect(0, kHead + d * (kCell + kGap), kLabelW, kCell), Qt::AlignLeft | Qt::AlignVCenter, i18n::text(kShort[d]));
        int count = 0;
        for (int hr = 0; hr < 24; ++hr) {
            const bool on = h_[size_t(d * 24 + hr)];
            count += on;
            p.setPen(Qt::NoPen);
            p.setBrush(on ? theme::c("#f5a524") : theme::c(hr % 6 == 0 ? "#2b3038" : "#23272e"));
            const QRectF r = cellRect(d, hr);
            p.drawRoundedRect(r, 4, 4);
            if (d * 24 + hr == hover) {
                p.setPen(QPen(theme::c("#e8eaed"), 1));
                p.setBrush(Qt::NoBrush);
                p.drawRoundedRect(r.adjusted(0.5, 0.5, -0.5, -0.5), 4, 4);
            }
        }
        p.setFont(f);
        p.setPen(theme::c("#9aa3af"));
        p.drawText(QRect(kLabelW + 24 * (kCell + kGap), kHead + d * (kCell + kGap), kCountW, kCell), Qt::AlignRight | Qt::AlignVCenter,
                   TR("%1 óra").arg(count));
    }
}

void LoggerWeekGrid::mousePressEvent(QMouseEvent *e)
{
    if (e->button() != Qt::LeftButton) return;
    int day = -1;
    const int c = cellAt(e->position().toPoint(), &day);
    if (day >= 0) {
        // a nap nevére kattintva az egész nap be/ki
        bool all = true;
        for (int hr = 0; hr < 24; ++hr) all = all && h_[size_t(day * 24 + hr)];
        for (int hr = 0; hr < 24; ++hr) h_[size_t(day * 24 + hr)] = !all;
        update();
        if (changed) changed();
        return;
    }
    if (c < 0) return;
    drag_ = h_[size_t(c)] ? 0 : 1;
    h_[size_t(c)] = drag_;
    update();
    if (changed) changed();
}

void LoggerWeekGrid::mouseMoveEvent(QMouseEvent *e)
{
    const int c = cellAt(e->position().toPoint());
    if (c >= 0) {
        setToolTip(QStringLiteral("%1 %2:00–%3:00").arg(i18n::text(kLong[c / 24])).arg(c % 24, 2, 10, QLatin1Char('0'))
                       .arg(c % 24 + 1, 2, 10, QLatin1Char('0')));
    } else {
        setToolTip(QString());
    }
    if (drag_ >= 0 && c >= 0 && h_[size_t(c)] != bool(drag_)) {
        h_[size_t(c)] = drag_;
        if (changed) changed();
    }
    update();
}

void LoggerWeekGrid::mouseReleaseEvent(QMouseEvent *)
{
    drag_ = -1;
}
