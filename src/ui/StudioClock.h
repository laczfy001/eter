// Stúdióóra: 60 pontos gyűrű (a másodperc vagy az óra végéig hátralévő perc) és szegmenses számjegyek.
// A színek alapból a kiválasztott színsémából jönnek (theme::c), ezért a világos és a sötét sémán is jól látszik.
#pragma once
#include <QColor>
#include <QTime>
#include <QWidget>

class StudioClock : public QWidget {
    Q_OBJECT
public:
    struct Style {
        bool ringIsMinutes = false;          // false: a gyűrű a másodperceket mutatja; true: az óra végéig hátralévő perceket
        QColor lit, five, off, digits;       // érvénytelen: a színsémából
        bool ghost = true;                   // halvány „8-as” szegmensek
        bool showSeconds = true;             // a másodperc a szám alatt
    };
    explicit StudioClock(QWidget *parent = nullptr);
    void setTime(const QTime &t);
    void setStyle(const Style &s);
    const Style &style() const { return style_; }
    QSize sizeHint() const override { return {240, 240}; }
    QSize minimumSizeHint() const override { return {110, 110}; }

protected:
    void paintEvent(QPaintEvent *) override;
    void changeEvent(QEvent *e) override;

private:
    void drawNumber(QPainter &p, const QString &text, double x, double y, double w, double h, double t, double gap,
                    const QColor &on, const QColor &off) const;
    static double numberWidth(const QString &text, double w, double t, double gap);
    QTime time_;
    Style style_;
};
