#include "FirstStartWizard.h"

#include "MainWindow.h"
#include "Theme.h"
#include "db/Database.h"
#include "i18n.h"

#include <QButtonGroup>
#include <QCheckBox>
#include <QComboBox>
#include <QFileDialog>
#include <QFormLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QListWidget>
#include <QPushButton>
#include <QRadioButton>
#include <QSettings>
#include <QSpinBox>
#include <QStackedWidget>
#include <QVBoxLayout>

namespace {

constexpr int kSteps = 6;

QLabel *caption(const QString &text)
{
    auto *l = new QLabel(text);
    l->setObjectName("caption");
    return l;
}

QLabel *small(const QString &text)
{
    auto *l = new QLabel(text);
    l->setObjectName("small");
    l->setWordWrap(true);
    return l;
}

QLabel *heading(const QString &text)
{
    auto *l = new QLabel(text);
    l->setStyleSheet(QStringLiteral("font-size: 20px; font-weight: 600;"));
    l->setWordWrap(true);
    return l;
}

} // namespace

bool FirstStartWizard::shouldRunAtStart(Database *db)
{
    if (QSettings().value(QStringLiteral("wizard/done"), false).toBool()) return false;
    return db && db->itemCount() == 0;
}

FirstStartWizard::FirstStartWizard(MainWindow *main, Database *db, QWidget *parent)
    : QDialog(parent), main_(main), db_(db)
{
    setObjectName("firstStartWizard");
    QSettings s;
    st_.language = i18n::language();
    st_.scheme = theme::currentSchemeId();
    st_.fontPx = theme::fontPx();
    st_.players = main_->playerCount();
    for (int i = 0; i < 3; ++i) st_.routes[i] = main_->routeOf(MainWindow::playerChannel(i));
    st_.routes[3] = main_->routeOf(eter::Engine::Pfl);
    const double duck = s.value("mic/duckDb", -12.0).toDouble();
    st_.duck = duck < -0.5;
    st_.duckDb = st_.duck ? duck : -12.0;
    st_.defaultCategories = db_->categories().isEmpty();
    st_.loggerOn = s.value("logger/enabled", false).toBool();
    const int days = s.value("logger/days", 30).toInt();
    st_.loggerForever = days <= 0;
    st_.loggerDays = days > 0 ? days : 30;
    initial_ = st_;
    resize(940, 640);
    build();
}

void FirstStartWizard::build()
{
    // Nyelvváltáskor az egész ablak újraépül az új nyelven (a választások az st_-ben maradnak).
    for (QWidget *c : findChildren<QWidget *>(QString(), Qt::FindDirectChildrenOnly)) {
        c->hide();
        c->deleteLater();
    }
    delete layout();
    summaryForm_ = nullptr;
    stepLabels_.clear();
    setWindowTitle(TR("Első beállítás – Éter"));

    auto *root = new QVBoxLayout(this);
    root->setContentsMargins(0, 0, 0, 0);
    root->setSpacing(0);
    auto *body = new QHBoxLayout;
    body->setSpacing(0);
    auto *side = new QWidget;
    side->setObjectName("wizardSteps");
    side->setFixedWidth(210);
    side->setStyleSheet(theme::css(QStringLiteral("#wizardSteps { background: #121418; border-right: 1px solid #30353e; }")));
    auto *sl = new QVBoxLayout(side);
    sl->setContentsMargins(16, 22, 12, 16);
    sl->setSpacing(4);
    sl->addWidget(caption(TR("ELSŐ BEÁLLÍTÁS")));
    sl->addSpacing(8);
    const QString names[kSteps] = {TR("Üdvözlés"), TR("Lejátszók"), TR("Hang"), TR("Hangtár"), TR("Stream, rögzítés"), TR("Kész")};
    for (int i = 0; i < kSteps; ++i) {
        auto *l = new QLabel(names[i]);
        l->setProperty("step", i);
        stepLabels_ << l;
        sl->addWidget(l);
    }
    sl->addStretch(1);
    body->addWidget(side);

    stack_ = new QStackedWidget;
    for (QWidget *w : {pageWelcome(), pagePlayers(), pageAudio(), pageLibrary(), pageStream(), pageDone()}) {
        auto *holder = new QWidget;
        auto *hl = new QVBoxLayout(holder);
        hl->setContentsMargins(34, 28, 34, 20);
        hl->addWidget(w);
        hl->addStretch(1);
        stack_->addWidget(holder);
    }
    body->addWidget(stack_, 1);
    root->addLayout(body, 1);

    auto *bar = new QWidget;
    bar->setObjectName("wizardBar");
    bar->setStyleSheet(theme::css(QStringLiteral("#wizardBar { border-top: 1px solid #30353e; }")));
    auto *bl = new QHBoxLayout(bar);
    bl->setContentsMargins(20, 12, 20, 12);
    auto *later = new QPushButton(TR("Most nem, később"));
    later->setToolTip(TR("A varázsló később az Eszközök menüből indítható"));
    back_ = new QPushButton(TR("Vissza"));
    skip_ = new QPushButton(TR("Lépés kihagyása"));
    skip_->setToolTip(TR("Ennek a lépésnek a beállításai maradnak, ahogy most vannak"));
    next_ = new QPushButton;
    next_->setObjectName("primary");
    next_->setDefault(true);
    bl->addWidget(later);
    bl->addStretch(1);
    bl->addWidget(back_);
    bl->addWidget(skip_);
    bl->addWidget(next_);
    root->addWidget(bar);

    connect(later, &QPushButton::clicked, this, [this] {
        QSettings().setValue(QStringLiteral("wizard/done"), true);
        reject();
    });
    connect(back_, &QPushButton::clicked, this, [this] { goTo(step_ - 1); });
    connect(skip_, &QPushButton::clicked, this, [this] {
        // A lépés választásai visszaállnak a varázsló előtti állapotra.
        const State &o = initial_;
        switch (step_) {
        case 1: st_.players = o.players; break;
        case 2:
            for (int i = 0; i < 4; ++i) st_.routes[i] = o.routes[i];
            st_.duck = o.duck;
            st_.duckDb = o.duckDb;
            break;
        case 3:
            st_.folders.clear();
            st_.defaultCategories = false;
            break;
        case 4:
            st_.openStream = false;
            st_.loggerOn = o.loggerOn;
            st_.loggerForever = o.loggerForever;
            st_.loggerDays = o.loggerDays;
            break;
        default: break;
        }
        const int at = step_ + 1;
        build();
        goTo(at);
    });
    connect(next_, &QPushButton::clicked, this, [this] {
        if (step_ + 1 >= kSteps) finish();
        else goTo(step_ + 1);
    });
    goTo(step_);
}

void FirstStartWizard::goTo(int step)
{
    step_ = std::clamp(step, 0, kSteps - 1);
    stack_->setCurrentIndex(step_);
    for (int i = 0; i < stepLabels_.size(); ++i) {
        QLabel *l = stepLabels_[i];
        const QString name = l->text().section(QStringLiteral(" · "), -1).remove(QStringLiteral("✓ "));
        if (i < step_) {
            l->setText(QStringLiteral("✓ ") + name);
            l->setStyleSheet(theme::css(QStringLiteral("padding: 7px 8px; color: #45d483;")));
        } else if (i == step_) {
            l->setText(QStringLiteral("%1 · %2").arg(i + 1).arg(name));
            l->setStyleSheet(theme::css(QStringLiteral("padding: 7px 8px; border-radius: 5px; background: #23272e; color: #f5a524; font-weight: 600;")));
        } else {
            l->setText(QStringLiteral("%1 · %2").arg(i + 1).arg(name));
            l->setStyleSheet(theme::css(QStringLiteral("padding: 7px 8px; color: #9aa3af;")));
        }
    }
    back_->setVisible(step_ > 0);
    skip_->setVisible(step_ > 0 && step_ < kSteps - 1);
    next_->setText(step_ == kSteps - 1 ? TR("Indítás") : TR("Tovább"));
    if (step_ == kSteps - 1) fillSummary();
}

QWidget *FirstStartWizard::pageWelcome()
{
    auto *w = new QWidget;
    auto *v = new QVBoxLayout(w);
    v->setContentsMargins(0, 0, 0, 0);
    v->setSpacing(12);
    v->addWidget(heading(TR("Üdv az Éterben!")));
    v->addWidget(small(TR("Néhány lépésben beállítjuk a stúdiót: hány lejátszóval dolgozol, hova szól a hang, hol vannak a "
                          "zenéid, és hova megy az adás. Minden lépés kihagyható, és később a Beállításokban bármi módosítható.")));
    v->addSpacing(6);
    v->addWidget(caption(TR("NYELV")));
    auto *lang = new QComboBox;
    lang->setObjectName("wizardLanguage");
    for (const QString &code : i18n::languages()) lang->addItem(i18n::languageName(code), code);
    lang->setCurrentIndex(std::max(0, lang->findData(st_.language)));
    lang->setMinimumWidth(240);
    auto *lr = new QHBoxLayout;
    lr->addWidget(lang);
    lr->addStretch(1);
    v->addLayout(lr);
    connect(lang, &QComboBox::activated, this, [this, lang] {
        st_.language = lang->currentData().toString();
        QSettings().setValue("ui/language", st_.language);
        i18n::setLanguage(st_.language);
        build();                    // a varázsló azonnal az új nyelven; a főablak a következő indításkor
        goTo(0);
    });
    v->addWidget(small(TR("A varázsló azonnal, a főablak a program következő indításakor vált nyelvet.")));
    v->addSpacing(6);
    v->addWidget(caption(TR("MEGJELENÉS")));
    auto *scheme = new QComboBox;
    scheme->setObjectName("wizardScheme");
    for (const theme::Scheme &s : theme::schemes()) scheme->addItem(s.name, s.id);
    scheme->setCurrentIndex(std::max(0, scheme->findData(st_.scheme)));
    auto *px = new QSpinBox;
    px->setRange(10, 20);
    px->setSuffix(QStringLiteral(" px"));
    px->setValue(st_.fontPx);
    auto *form = new QFormLayout;
    form->addRow(TR("Színséma"), scheme);
    form->addRow(TR("Betűméret"), px);
    v->addLayout(form);
    connect(scheme, &QComboBox::activated, this, [this, scheme] {
        // Élő előnézet: a séma azonnal érvényes.
        st_.scheme = scheme->currentData().toString();
        const theme::Scheme s = theme::scheme(st_.scheme);
        if (!s.id.isEmpty()) theme::setCurrentColors(s.colors, s.id);
    });
    connect(px, &QSpinBox::valueChanged, this, [this](int value) {
        st_.fontPx = value;
        QSettings().setValue(QStringLiteral("ui/fontPx"), value);
        theme::reapply();
    });
    return w;
}

QWidget *FirstStartWizard::pagePlayers()
{
    auto *w = new QWidget;
    auto *v = new QVBoxLayout(w);
    v->setContentsMargins(0, 0, 0, 0);
    v->setSpacing(12);
    v->addWidget(heading(TR("Hány lejátszóval dolgozol?")));
    v->addWidget(small(TR("A lejátszók felváltva viszik a playlist elemeit. A beállítás később a Beállítások → Általános és "
                          "hang lapon módosítható.")));
    auto *group = new QButtonGroup(w);
    auto card = [&](int n, const QString &title, const QString &text) {
        auto *box = new QWidget;
        box->setObjectName("playerChoice");
        auto *bl = new QVBoxLayout(box);
        bl->setContentsMargins(14, 12, 14, 12);
        auto *rb = new QRadioButton(title);
        rb->setObjectName(n == 2 ? "wizardTwoPlayers" : "wizardThreePlayers");
        rb->setStyleSheet(QStringLiteral("font-size: 15px; font-weight: 600;"));
        rb->setChecked(st_.players == n);
        group->addButton(rb, n);
        bl->addWidget(rb);
        auto *letters = new QHBoxLayout;
        for (int i = 0; i < n; ++i) {
            auto *b = new QLabel(MainWindow::playerLetter(i));
            b->setObjectName(QStringLiteral("badge%1").arg(i + 1));
            b->setAlignment(Qt::AlignCenter);
            b->setFixedSize(26, 26);
            letters->addWidget(b);
        }
        letters->addStretch(1);
        bl->addLayout(letters);
        bl->addWidget(small(text));
        box->setStyleSheet(theme::css(QStringLiteral("#playerChoice { background: #23272e; border: 1px solid #30353e; border-radius: 8px; }")));
        return box;
    };
    auto *row = new QHBoxLayout;
    row->setSpacing(14);
    row->addWidget(card(2, TR("2 lejátszó (A, B)"),
                        TR("Egyszerűbb, kevesebb helyet foglal. Klasszikus keverőpult két faderrel, egyszerű átúsztatások.")), 1);
    row->addWidget(card(3, TR("3 lejátszó (A, B, C)"),
                        TR("Rövid elemek (jingle, intro) átfedése és hármas átmenetek is mehetnek, a harmadik elem előre be "
                           "van töltve.")), 1);
    v->addLayout(row);
    v->addWidget(small(TR("Két lejátszónál a C eltűnik: nem kap elemet, nincs kimenete, és a mixerben sem látszik. Ha egy "
                          "átmenethez három kellene, az Éter megvárja, amíg egy lejátszó felszabadul.")));
    connect(group, &QButtonGroup::idClicked, this, [this](int n) { st_.players = n; });
    return w;
}

QWidget *FirstStartWizard::pageAudio()
{
    auto *w = new QWidget;
    auto *v = new QVBoxLayout(w);
    v->setContentsMargins(0, 0, 0, 0);
    v->setSpacing(12);
    v->addWidget(heading(TR("Hova szól a hang?")));
    v->addWidget(small(TR("Minden lejátszó mehet külön hangkártyára (így külön fadert kap a keverőpulton), vagy mind "
                          "ugyanarra a kimenetre.")));
    v->addWidget(caption(TR("KIMENETEK")));
    auto *grid = new QGridLayout;
    grid->setHorizontalSpacing(10);
    grid->setColumnStretch(2, 1);
    const QStringList devices = main_->deviceNames();
    const QString names[4] = {TR("A lejátszó"), TR("B lejátszó"), TR("C lejátszó"), TR("Előhallgatás (PFL)")};
    const char *badges[4] = {"badge1", "badge2", "badge3", "badgeP"};
    const QString letters[4] = {QStringLiteral("A"), QStringLiteral("B"), QStringLiteral("C"), QStringLiteral("P")};
    int row = 0;
    for (int i = 0; i < 4; ++i) {
        if (i == 2 && st_.players < 3) continue;     // két lejátszónál a C sora nem kell
        auto *badge = new QLabel(letters[i]);
        badge->setObjectName(badges[i]);
        badge->setAlignment(Qt::AlignCenter);
        auto *combo = new QComboBox;
        combo->setObjectName(QStringLiteral("wizardOut%1").arg(i));
        combo->addItem(TR("Alapértelmezett kimenet"), QString());
        for (const QString &d : devices) combo->addItem(d, d);
        combo->setCurrentIndex(std::max(0, combo->findData(st_.routes[i])));
        auto *test = new QPushButton(TR("Teszthang"));
        grid->addWidget(badge, row, 0);
        grid->addWidget(new QLabel(names[i]), row, 1);
        grid->addWidget(combo, row, 2);
        grid->addWidget(test, row, 3);
        ++row;
        connect(combo, &QComboBox::activated, this, [this, i, combo] { st_.routes[i] = combo->currentData().toString(); });
        connect(test, &QPushButton::clicked, this, [this, i, combo] {
            // A teszthanghoz a választott kimenet azonnal érvényes (a varázsló végén úgyis ez marad).
            const int ch = i < 3 ? int(MainWindow::playerChannel(i)) : int(eter::Engine::Pfl);
            main_->changeRoute(ch, combo->currentData().toString());
            main_->engine()->testTone(static_cast<eter::Engine::Channel>(ch));
        });
    }
    v->addLayout(grid);
    v->addWidget(small(TR("A cartwall alapból az A lejátszó kimenetén szól; ez a Beállításokban módosítható.")));
    v->addSpacing(4);
    v->addWidget(caption(TR("MIKROFON")));
    auto *duck = new QCheckBox(TR("Bekapcsolt mikrofonnál (ON AIR) halkuljanak a lejátszók"));
    duck->setObjectName("wizardDuck");
    duck->setChecked(st_.duck);
    auto *db = new QSpinBox;
    db->setRange(-40, -1);
    db->setSuffix(QStringLiteral(" dB"));
    db->setValue(int(st_.duckDb));
    db->setEnabled(st_.duck);
    auto *dr = new QHBoxLayout;
    dr->addWidget(duck);
    dr->addSpacing(12);
    dr->addWidget(db);
    dr->addStretch(1);
    v->addLayout(dr);
    v->addWidget(small(TR("A mikrofon hangját a keverőpult viszi; az Éter csak halkít, naplóz és jelez.")));
    connect(duck, &QCheckBox::toggled, this, [this, db](bool on) {
        st_.duck = on;
        db->setEnabled(on);
    });
    connect(db, &QSpinBox::valueChanged, this, [this](int value) { st_.duckDb = value; });
    return w;
}

QWidget *FirstStartWizard::pageLibrary()
{
    auto *w = new QWidget;
    auto *v = new QVBoxLayout(w);
    v->setContentsMargins(0, 0, 0, 0);
    v->setSpacing(12);
    v->addWidget(heading(TR("Hol vannak a zenéid?")));
    v->addWidget(small(TR("Add meg a mappákat. A varázsló végén az importálás ablakában választhatod ki a kategóriát; a "
                          "fájlokat az Éter a háttérben elemzi (hangerő, tempó, intró).")));
    v->addWidget(caption(TR("MAPPÁK")));
    auto *list = new QListWidget;
    list->setObjectName("wizardFolders");
    list->setMaximumHeight(130);
    list->addItems(st_.folders);
    v->addWidget(list);
    auto *br = new QHBoxLayout;
    auto *add = new QPushButton(TR("Mappa hozzáadása…"));
    auto *remove = new QPushButton(TR("Eltávolítás"));
    br->addWidget(add);
    br->addWidget(remove);
    br->addStretch(1);
    v->addLayout(br);
    connect(add, &QPushButton::clicked, this, [this, list] {
        const QString d = QFileDialog::getExistingDirectory(this, TR("Zenemappa"));
        if (d.isEmpty() || st_.folders.contains(d)) return;
        st_.folders << d;
        list->addItem(d);
    });
    connect(remove, &QPushButton::clicked, this, [this, list] {
        const int r = list->currentRow();
        if (r < 0) return;
        st_.folders.removeAt(r);
        delete list->takeItem(r);
    });
    v->addSpacing(4);
    v->addWidget(caption(TR("KATEGÓRIÁK")));
    const bool empty = db_->categories().isEmpty();
    auto *cats = new QCheckBox(TR("Alap kategóriák létrehozása: Zene, Jingle, Reklám, Hírek, Voice track"));
    cats->setObjectName("wizardCategories");
    cats->setChecked(st_.defaultCategories && empty);
    cats->setEnabled(empty);
    v->addWidget(cats);
    v->addWidget(small(empty ? TR("Bármikor átnevezhetők; az Ütemező órasablonjai ezekből válogatnak.")
                             : TR("Már vannak kategóriák, ezért ez a lépés nem hoz létre újakat.")));
    connect(cats, &QCheckBox::toggled, this, [this](bool on) { st_.defaultCategories = on; });
    return w;
}

QWidget *FirstStartWizard::pageStream()
{
    auto *w = new QWidget;
    auto *v = new QVBoxLayout(w);
    v->setContentsMargins(0, 0, 0, 0);
    v->setSpacing(12);
    v->addWidget(heading(TR("Megy az adás az internetre?")));
    v->addWidget(small(TR("Ha van Icecast- vagy Shoutcast-szervered, a varázsló végén megnyílik a Stream oldal, ahol "
                          "beállíthatod (szerver, mount, jelszó, formátum). Ha nincs, hagyd ki: az Éter streaming nélkül is "
                          "teljes értékű lejátszó.")));
    auto *stream = new QCheckBox(TR("Van stream-szerverem: a varázsló végén nyisd meg a Stream beállításait"));
    stream->setObjectName("wizardStream");
    stream->setChecked(st_.openStream);
    v->addWidget(stream);
    connect(stream, &QCheckBox::toggled, this, [this](bool on) { st_.openStream = on; });
    v->addSpacing(4);
    v->addWidget(caption(TR("ADÁSRÖGZÍTÉS")));
    auto *logger = new QCheckBox(TR("Az adás rögzítése óránkénti MP3-fájlokba (logger)"));
    logger->setObjectName("wizardLogger");
    logger->setChecked(st_.loggerOn);
    v->addWidget(logger);
    auto *days = new QSpinBox;
    days->setRange(1, 3650);
    days->setSuffix(TR(" nap"));
    days->setValue(st_.loggerDays);
    auto *keepForever = new QCheckBox(TR("Örökre megőrzés (soha nem töröl)"));
    keepForever->setChecked(st_.loggerForever);
    days->setEnabled(st_.loggerOn && !st_.loggerForever);
    keepForever->setEnabled(st_.loggerOn);
    auto *kr = new QHBoxLayout;
    kr->addWidget(new QLabel(TR("Megőrzés")));
    kr->addWidget(days);
    kr->addSpacing(12);
    kr->addWidget(keepForever);
    kr->addStretch(1);
    v->addLayout(kr);
    v->addWidget(small(TR("A mappa, a minőség és az automatikus beszédfelvétel a Beállítások → Adásrögzítés lapon állítható.")));
    auto sync = [this, days, keepForever] {
        days->setEnabled(st_.loggerOn && !st_.loggerForever);
        keepForever->setEnabled(st_.loggerOn);
    };
    connect(logger, &QCheckBox::toggled, this, [this, sync](bool on) {
        st_.loggerOn = on;
        sync();
    });
    connect(keepForever, &QCheckBox::toggled, this, [this, sync](bool on) {
        st_.loggerForever = on;
        sync();
    });
    connect(days, &QSpinBox::valueChanged, this, [this](int value) { st_.loggerDays = value; });
    return w;
}

QWidget *FirstStartWizard::pageDone()
{
    auto *w = new QWidget;
    auto *v = new QVBoxLayout(w);
    v->setContentsMargins(0, 0, 0, 0);
    v->setSpacing(12);
    v->addWidget(heading(TR("Kész a stúdió")));
    v->addWidget(small(TR("Ezeket állítod be. Bármelyik módosítható a Beállításokban, a varázsló pedig újra elindítható: "
                          "Eszközök → Első beállítás varázsló…")));
    summaryForm_ = new QFormLayout;
    summaryForm_->setHorizontalSpacing(18);
    summaryForm_->setVerticalSpacing(8);
    v->addLayout(summaryForm_);
    return w;
}

QList<QPair<QString, QString>> FirstStartWizard::summaryRows() const
{
    QList<QPair<QString, QString>> rows;
    auto out = [this](int i) { return st_.routes[i].isEmpty() ? TR("alapértelmezett") : st_.routes[i]; };
    QString outs = QStringLiteral("A: %1 · B: %2").arg(out(0), out(1));
    if (st_.players == 3) outs += QStringLiteral(" · C: %1").arg(out(2));
    outs += TR(" · előhallgatás: %1").arg(out(3));
    rows << qMakePair(TR("Nyelv, megjelenés"),
                      QStringLiteral("%1 · %2 · %3 px").arg(i18n::languageName(st_.language), theme::scheme(st_.scheme).name).arg(st_.fontPx));
    rows << qMakePair(TR("Lejátszók"), st_.players == 2 ? TR("2 lejátszó (A, B)") : TR("3 lejátszó (A, B, C)"));
    rows << qMakePair(TR("Kimenetek"), outs);
    rows << qMakePair(TR("Mikrofon"), st_.duck ? TR("ON AIR alatt %1 dB").arg(QString::number(int(st_.duckDb)).replace(QLatin1Char('-'), QStringLiteral("−")))
                                               : TR("nem halkít"));
    rows << qMakePair(TR("Hangtár"), (st_.folders.isEmpty() ? TR("nincs új mappa") : TR("%1 mappa importálása").arg(st_.folders.size()))
                                         + (st_.defaultCategories && db_->categories().isEmpty() ? TR(" · alap kategóriák") : QString()));
    rows << qMakePair(TR("Stream"), st_.openStream ? TR("a Stream oldal megnyílik") : TR("most nem"));
    rows << qMakePair(TR("Adásrögzítés"), !st_.loggerOn ? TR("kikapcsolva")
                                          : st_.loggerForever ? TR("bekapcsolva · örökre megőrzi")
                                                              : TR("bekapcsolva · %1 nap").arg(st_.loggerDays));
    return rows;
}

QString FirstStartWizard::summary() const
{
    QStringList lines;
    for (const auto &r : summaryRows()) lines << r.first + QStringLiteral(": ") + r.second;
    return lines.join(QLatin1Char('\n'));
}

void FirstStartWizard::fillSummary()
{
    if (!summaryForm_) return;
    while (summaryForm_->rowCount() > 0) summaryForm_->removeRow(0);
    for (const auto &r : summaryRows()) {
        auto *k = new QLabel(r.first);
        k->setObjectName("small");
        auto *v = new QLabel(r.second);
        v->setWordWrap(true);
        summaryForm_->addRow(k, v);
    }
}

void FirstStartWizard::finish()
{
    QSettings s;
    // Lejátszók és kimenetek
    main_->setPlayerCount(st_.players);
    for (int i = 0; i < 4; ++i) {
        if (i == 2 && st_.players < 3) continue;
        const int ch = i < 3 ? int(MainWindow::playerChannel(i)) : int(eter::Engine::Pfl);
        if (main_->routeOf(ch) != st_.routes[i]) main_->changeRoute(ch, st_.routes[i]);
    }
    // Mikrofon
    s.setValue("mic/duckDb", st_.duck ? st_.duckDb : 0.0);
    main_->reloadMicSettings();
    // Kategóriák
    if (st_.defaultCategories && db_->categories().isEmpty()) {
        db_->addCategory(TR("Zene"), "music", "#5cb0ff");
        db_->addCategory(TR("Jingle"), "jingle", "#f5a524");
        db_->addCategory(TR("Reklám"), "ad", "#ff8f85");
        db_->addCategory(TR("Hírek"), "news", "#45d483");
        db_->addCategory(TR("Voice track"), "voicetrack", "#c084fc");
    }
    // Adásrögzítés
    s.setValue("logger/enabled", st_.loggerOn);
    s.setValue("logger/days", st_.loggerForever ? 0 : st_.loggerDays);
    main_->configureLogger();
    s.setValue(QStringLiteral("wizard/done"), true);
    accept();
    // A varázsló után: importálás és a Stream oldal (a főablakból, hogy a varázsló már bezárult).
    main_->afterFirstStartWizard(st_.folders, st_.openStream);
}
