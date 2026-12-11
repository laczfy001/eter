// Beállítások → Webhookok és Beállítások → Mikrofon (ON AIR).
#include "ui/SettingsDialog.h"
#include "ui/Shortcuts.h"

#include "i18n.h"
#include "net/Webhooks.h"
#include "ui/MainWindow.h"

#include <QApplication>
#include <QButtonGroup>
#include <QPointer>
#include <QCheckBox>
#include <QComboBox>
#include <QDoubleSpinBox>
#include <QFormLayout>
#include <QGridLayout>
#include <QHBoxLayout>
#include <QKeySequenceEdit>
#include <QLabel>
#include <QLineEdit>
#include <QListWidget>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QRadioButton>
#include <QSettings>
#include <QSpinBox>
#include <QToolButton>
#include <QVBoxLayout>
#include <memory>

namespace {

QLabel *caption(const QString &t)
{
    auto *c = new QLabel(t);
    c->setObjectName("caption");
    return c;
}

QLabel *small(const QString &t)
{
    auto *l = new QLabel(t);
    l->setObjectName("small");
    l->setWordWrap(true);
    return l;
}

QPlainTextEdit *mono(int height)
{
    auto *e = new QPlainTextEdit;
    e->setObjectName("mono");
    e->setFixedHeight(height);
    e->setTabChangesFocus(true);
    e->setLineWrapMode(QPlainTextEdit::NoWrap);
    return e;
}

} // namespace

void SettingsDialog::addWebhooksPage(QVBoxLayout *root)
{
    Webhooks *wh = main_->webhooks();
    root->addWidget(caption(TR("WEBHOOKOK")));
    root->addWidget(small(TR("Egy-egy URL, amit az Éter meghív, amikor valami történik: új elem megy adásba (Discord bot, OBS "
                             "felirat), elindul egy cartwall gomb, be- vagy kikapcsolják a Mikrofon gombot (ON AIR lámpa), leáll az "
                             "adás. A hívás a háttérben megy, időkorláttal: egy elérhetetlen szerver nem akasztja meg az adást.")));
    if (!wh) return;

    auto hooks = std::make_shared<QVector<Webhooks::Hook>>(wh->hooks());
    auto cur = std::make_shared<int>(-1);
    auto loading = std::make_shared<bool>(false);

    // Fölül a lista és mellette a napló, alatta a kijelölt webhook (keskenyebb ablakban is elfér).
    auto *top = new QHBoxLayout;
    top->setSpacing(16);
    root->addLayout(top);
    auto *body = new QVBoxLayout;
    body->setSpacing(0);
    root->addLayout(body, 1);

    auto *left = new QVBoxLayout;
    left->setSpacing(6);
    auto *list = new QListWidget;
    list->setObjectName("webhookList");
    list->setMinimumWidth(260);
    list->setFixedHeight(200);
    auto *btnRow = new QHBoxLayout;
    auto *add = new QPushButton(TR("+ Új webhook"));
    auto *del = new QPushButton(TR("Törlés"));
    del->setProperty("danger", true);
    btnRow->addWidget(add);
    btnRow->addWidget(del);
    btnRow->addStretch(1);
    left->addLayout(btnRow);
    left->addWidget(list);
    top->addLayout(left, 1);
    auto *logCol = new QVBoxLayout;
    logCol->setSpacing(6);
    logCol->addWidget(caption(TR("NAPLÓ (UTOLSÓ HÍVÁSOK)")));
    auto *log = mono(200 + 6);
    log->setObjectName("webhookLog");
    log->setReadOnly(true);
    logCol->addWidget(log);
    top->addLayout(logCol, 1);

    // Jobb oldal: a kijelölt webhook
    auto *editor = new QWidget;
    auto *g = new QGridLayout(editor);
    g->setContentsMargins(0, 0, 0, 0);
    g->setHorizontalSpacing(10);
    g->setVerticalSpacing(8);
    int r = 0;
    g->addWidget(caption(TR("A KIJELÖLT WEBHOOK")), r++, 0, 1, 2);
    auto *name = new QLineEdit;
    name->setObjectName("webhookName");
    g->addWidget(new QLabel(TR("Név")), r, 0);
    g->addWidget(name, r++, 1);
    auto *evGroup = new QButtonGroup(editor);
    auto *evBox = new QWidget;
    evBox->setObjectName("segment");
    evBox->setAttribute(Qt::WA_StyledBackground);
    auto *evl = new QHBoxLayout(evBox);
    evl->setContentsMargins(2, 2, 2, 2);
    evl->setSpacing(2);
    for (int e = 0; e < Webhooks::kEvents; ++e) {
        auto *b = new QToolButton;
        b->setText(Webhooks::eventLabel(Webhooks::Event(e)));
        b->setCheckable(true);
        evGroup->addButton(b, e);
        evl->addWidget(b);
    }
    evBox->setSizePolicy(QSizePolicy::Maximum, QSizePolicy::Fixed);
    g->addWidget(new QLabel(TR("Esemény")), r, 0);
    g->addWidget(evBox, r++, 1, Qt::AlignLeft);
    auto *evHelp = small(QString());
    g->addWidget(evHelp, r++, 1);
    auto *onlyLabel = new QLabel(TR("Csak ha"));
    auto *onlyBox = new QWidget;
    auto *ol = new QHBoxLayout(onlyBox);
    ol->setContentsMargins(0, 0, 0, 0);
    ol->setSpacing(16);
    auto *music = new QCheckBox(TR("zene"));
    auto *other = new QCheckBox(TR("jingle, sweeper, reklám, egyéb"));
    auto *vt = new QCheckBox(TR("voice track"));
    ol->addWidget(music);
    ol->addWidget(other);
    ol->addWidget(vt);
    ol->addStretch(1);
    g->addWidget(onlyLabel, r, 0);
    g->addWidget(onlyBox, r++, 1);
    auto *method = new QComboBox;
    method->addItems({QStringLiteral("GET"), QStringLiteral("POST"), QStringLiteral("PUT"), QStringLiteral("PATCH"), QStringLiteral("DELETE")});
    auto *url = new QLineEdit;
    url->setObjectName("webhookUrl");
    url->setPlaceholderText(QStringLiteral("https://example.com/hook?title=%title%"));
    auto *reqRow = new QHBoxLayout;
    reqRow->addWidget(method);
    reqRow->addWidget(url, 1);
    g->addWidget(new QLabel(TR("Kérés")), r, 0);
    g->addLayout(reqRow, r++, 1);
    auto *headers = mono(48);
    headers->setPlaceholderText(TR("Soronként: Név: érték (például Authorization: Bearer …)"));
    g->addWidget(new QLabel(TR("Fejlécek")), r, 0, Qt::AlignTop);
    g->addWidget(headers, r++, 1);
    auto *typeRow = new QHBoxLayout;
    auto *tJson = new QRadioButton(QStringLiteral("JSON"));
    auto *tForm = new QRadioButton(TR("űrlap"));
    auto *tText = new QRadioButton(TR("szöveg"));
    auto *typeGroup = new QButtonGroup(editor);
    typeGroup->addButton(tJson, 0);
    typeGroup->addButton(tForm, 1);
    typeGroup->addButton(tText, 2);
    typeRow->addWidget(tJson);
    typeRow->addWidget(tForm);
    typeRow->addWidget(tText);
    typeRow->addStretch(1);
    auto *noBody = small(TR("GET és DELETE kérésnél nincs törzs"));
    typeRow->addWidget(noBody);
    auto *bodyEdit = mono(130);
    bodyEdit->setObjectName("webhookBody");
    // A helyettesítők két sorban (a szélességhez igazodva ne lógjanak ki).
    auto *tokRow = new QGridLayout;
    tokRow->setHorizontalSpacing(4);
    tokRow->setVerticalSpacing(4);
    tokRow->setContentsMargins(0, 0, 0, 0);
    tokRow->addWidget(small(TR("Beszúrás:")), 0, 0);
    QVector<QToolButton *> tokBtns;
    const QStringList toks = Webhooks::tokens();
    const int perRow = (int(toks.size()) + 1) / 2;
    for (int i = 0; i < toks.size(); ++i) {
        auto *b = new QToolButton;
        b->setText(toks[i]);
        b->setFocusPolicy(Qt::NoFocus);
        b->setObjectName("tokenButton");
        tokRow->addWidget(b, i / perRow, 1 + i % perRow);
        tokBtns << b;
    }
    tokRow->setColumnStretch(perRow + 1, 1);
    auto *bodyCol = new QVBoxLayout;
    bodyCol->setSpacing(4);
    bodyCol->addLayout(typeRow);
    bodyCol->addWidget(bodyEdit);
    auto *tokWrap = new QWidget;
    tokWrap->setLayout(tokRow);
    bodyCol->addWidget(tokWrap);
    g->addWidget(new QLabel(TR("Törzs")), r, 0, Qt::AlignTop);
    g->addLayout(bodyCol, r++, 1);
    auto *preview = new QLabel;
    preview->setObjectName("mono");
    preview->setWordWrap(true);
    preview->setTextInteractionFlags(Qt::TextSelectableByMouse);
    g->addWidget(new QLabel(TR("Előnézet")), r, 0, Qt::AlignTop);
    g->addWidget(preview, r++, 1);
    auto *foot = new QHBoxLayout;
    auto *enabled = new QCheckBox(TR("Bekapcsolva"));
    auto *timeout = new QSpinBox;
    timeout->setRange(1, 60);
    timeout->setSuffix(TR(" mp"));
    auto *testRes = new QLabel;
    testRes->setObjectName("small");
    auto *test = new QPushButton(TR("Teszt küldése"));
    test->setProperty("accent", true);
    test->setToolTip(TR("A webhook meghívása mintaadatokkal (Calvin Harris – Feel So Close)"));
    foot->addWidget(enabled);
    foot->addSpacing(16);
    foot->addWidget(new QLabel(TR("Időkorlát")));
    foot->addWidget(timeout);
    foot->addStretch(1);
    foot->addWidget(testRes);
    foot->addWidget(test);
    g->addLayout(foot, r++, 0, 1, 2);
    g->setColumnStretch(1, 1);
    body->addSpacing(12);
    body->addWidget(editor);

    auto itemText = [wh](const Webhooks::Hook &h) {
        const QString st = wh->status(h.id);
        return QStringLiteral("%1 · %2\n%3 %4%5")
            .arg(h.name.isEmpty() ? TR("(névtelen)") : h.name, Webhooks::eventLabel(h.event), h.method,
                 Webhooks::maskedUrl(h.url), st.isEmpty() ? QString() : QStringLiteral("\n") + st);
    };
    auto refreshList = [=] {
        const bool was = *loading;
        *loading = true;
        while (list->count() > hooks->size()) delete list->takeItem(list->count() - 1);
        for (int i = 0; i < hooks->size(); ++i) {
            const Webhooks::Hook &h = hooks->at(i);
            QListWidgetItem *it = i < list->count() ? list->item(i) : new QListWidgetItem(list);
            it->setText(itemText(h));
            it->setFlags(it->flags() | Qt::ItemIsUserCheckable);
            it->setCheckState(h.enabled ? Qt::Checked : Qt::Unchecked);
            const QString st = wh->status(h.id);
            it->setForeground(!st.isEmpty() && !wh->statusOk(h.id) ? QColor("#ff8a84") : QColor());
        }
        *loading = was;
    };
    auto refreshLog = [wh, log] {
        QStringList lines;
        for (const Webhooks::LogEntry &e : wh->log())
            lines << QStringLiteral("%1  %2  %3  %4").arg(e.at.toString("HH:mm:ss"), e.name, e.what, e.result);
        log->setPlainText(lines.isEmpty() ? TR("Még nem volt hívás.") : lines.join('\n'));
    };
    auto updatePreview = [=] {
        if (*cur < 0 || *cur >= hooks->size()) {
            preview->clear();
            return;
        }
        const Webhooks::Hook &h = hooks->at(*cur);
        const Webhooks::Prepared p = Webhooks::prepare(h, Webhooks::sampleVars(h.event));
        QString t = p.method + QLatin1Char(' ') + (p.error.isEmpty() ? p.url : p.error);
        if (!p.body.isEmpty()) t += QStringLiteral("\n") + p.body;
        preview->setText(t.toHtmlEscaped().replace(QLatin1Char('\n'), QStringLiteral("<br>")).replace(QStringLiteral("  "), QStringLiteral("&nbsp; ")));
        const bool hasBody = p.method != QLatin1String("GET") && p.method != QLatin1String("DELETE");
        bodyEdit->setEnabled(hasBody);
        for (QAbstractButton *b : typeGroup->buttons()) b->setEnabled(hasBody);
        noBody->setVisible(!hasBody);
    };
    auto save = [=] {
        if (*loading) return;
        wh->setHooks(*hooks);
        refreshList();
        updatePreview();
    };
    auto load = [=](int i) {
        *cur = i;
        *loading = true;
        const bool has = i >= 0 && i < hooks->size();
        editor->setEnabled(has);
        del->setEnabled(has);
        const Webhooks::Hook h = has ? hooks->at(i) : Webhooks::Hook();
        name->setText(h.name);
        if (QAbstractButton *b = evGroup->button(int(h.event))) b->setChecked(true);
        evHelp->setText(Webhooks::eventHelp(h.event));
        onlyLabel->setVisible(h.event == Webhooks::Track);
        onlyBox->setVisible(h.event == Webhooks::Track);
        music->setChecked(h.music);
        other->setChecked(h.other);
        vt->setChecked(h.vt);
        method->setCurrentText(h.method);
        url->setText(h.url);
        headers->setPlainText(h.headers);
        if (QAbstractButton *b = typeGroup->button(int(h.bodyType))) b->setChecked(true);
        bodyEdit->setPlainText(h.body);
        enabled->setChecked(h.enabled);
        timeout->setValue(h.timeoutS);
        const QString st = wh->status(h.id);
        testRes->setText(st);
        *loading = false;
        updatePreview();
    };
    auto edit = [=](auto fn) {
        return [=](auto &&...) {
            if (*loading || *cur < 0 || *cur >= hooks->size()) return;
            fn((*hooks)[*cur]);
            save();
        };
    };

    connect(name, &QLineEdit::textEdited, this, edit([name](Webhooks::Hook &h) { h.name = name->text(); }));
    connect(evGroup, &QButtonGroup::idClicked, this, [=](int id) {
        if (*loading || *cur < 0) return;
        Webhooks::Hook &h = (*hooks)[*cur];
        const Webhooks::Event was = h.event;
        h.event = Webhooks::Event(id);
        if (h.name == Webhooks::eventLabel(was)) h.name = Webhooks::eventLabel(h.event);
        save();
        load(*cur);
    });
    connect(music, &QCheckBox::toggled, this, edit([music](Webhooks::Hook &h) { h.music = music->isChecked(); }));
    connect(other, &QCheckBox::toggled, this, edit([other](Webhooks::Hook &h) { h.other = other->isChecked(); }));
    connect(vt, &QCheckBox::toggled, this, edit([vt](Webhooks::Hook &h) { h.vt = vt->isChecked(); }));
    connect(method, &QComboBox::currentTextChanged, this, edit([method](Webhooks::Hook &h) { h.method = method->currentText(); }));
    connect(url, &QLineEdit::textEdited, this, edit([url](Webhooks::Hook &h) { h.url = url->text().trimmed(); }));
    connect(headers, &QPlainTextEdit::textChanged, this, edit([headers](Webhooks::Hook &h) { h.headers = headers->toPlainText(); }));
    connect(typeGroup, &QButtonGroup::idClicked, this, edit([typeGroup](Webhooks::Hook &h) { h.bodyType = Webhooks::BodyType(typeGroup->checkedId()); }));
    connect(bodyEdit, &QPlainTextEdit::textChanged, this, edit([bodyEdit](Webhooks::Hook &h) { h.body = bodyEdit->toPlainText(); }));
    connect(enabled, &QCheckBox::toggled, this, edit([enabled](Webhooks::Hook &h) { h.enabled = enabled->isChecked(); }));
    connect(timeout, &QSpinBox::valueChanged, this, edit([timeout](Webhooks::Hook &h) { h.timeoutS = timeout->value(); }));
    // A helyettesítő oda kerül, ahol legutóbb a kurzor volt (az URL-be vagy a törzsbe).
    auto lastUrl = std::make_shared<bool>(false);
    connect(qApp, &QApplication::focusChanged, this, [url, bodyEdit, lastUrl](QWidget *, QWidget *now) {
        if (now == url) *lastUrl = true;
        else if (now == bodyEdit) *lastUrl = false;
    });
    for (QToolButton *b : tokBtns)
        connect(b, &QToolButton::clicked, this, [=] {
            if (*lastUrl || !bodyEdit->isEnabled()) {
                url->insert(b->text());
                if (*cur >= 0) (*hooks)[*cur].url = url->text().trimmed();
                save();
            } else {
                bodyEdit->insertPlainText(b->text());
            }
        });
    connect(list, &QListWidget::currentRowChanged, this, [=](int row) { load(row); });
    connect(list, &QListWidget::itemChanged, this, [=](QListWidgetItem *it) {
        if (*loading) return;
        const int i = list->row(it);
        if (i < 0 || i >= hooks->size()) return;
        (*hooks)[i].enabled = it->checkState() == Qt::Checked;
        save();
        if (i == *cur) {
            *loading = true;
            enabled->setChecked((*hooks)[i].enabled);
            *loading = false;
        }
    });
    connect(add, &QPushButton::clicked, this, [=] {
        hooks->push_back(Webhooks::newHook(Webhooks::Track));
        save();
        list->setCurrentRow(hooks->size() - 1);
        name->setFocus();
        name->selectAll();
    });
    connect(del, &QPushButton::clicked, this, [=] {
        if (*cur < 0 || *cur >= hooks->size()) return;
        hooks->removeAt(*cur);
        save();
        const int next = std::min(*cur, int(hooks->size()) - 1);
        list->setCurrentRow(next);
        load(next);
    });
    connect(test, &QPushButton::clicked, this, [=] {
        if (*cur < 0 || *cur >= hooks->size()) return;
        testRes->setText(TR("küldés…"));
        QPointer<QLabel> res(testRes);
        wh->test(hooks->at(*cur), [res](bool ok, const QString &result) {
            if (!res) return;
            res->setText(ok ? result : TR("hiba: %1").arg(result));
            res->setStyleSheet(ok ? QStringLiteral("color: #3fb950;") : QStringLiteral("color: #ff8a84;"));
        });
    });
    connect(wh, &Webhooks::logChanged, this, [=] {
        refreshLog();
        refreshList();
    });

    refreshList();
    refreshLog();
    list->setCurrentRow(hooks->isEmpty() ? -1 : 0);
    load(hooks->isEmpty() ? -1 : 0);
}

void SettingsDialog::addMicPage(QVBoxLayout *root)
{
    root->addWidget(caption(TR("MIKROFON (ON AIR)")));
    root->addWidget(small(TR("A Mikrofon gomb az Adásvezérlés panelen: jelez (webhook, például ON AIR lámpa; adásnapló; „ON AIR” felirat "
                             "az óránál), és amíg be van kapcsolva, halkítja a lejátszókat (a cartwall és a voice track nem halkul). "
                             "A mikrofon hangja nem megy át a programon: a keverőpultodon szól.")));
    QSettings s;
    auto *form = new QFormLayout;
    form->setHorizontalSpacing(14);
    form->setVerticalSpacing(10);
    auto *button = new QCheckBox(TR("Mikrofon gomb az adásvezérlésben"));
    button->setChecked(s.value("mic/button", true).toBool());
    form->addRow(TR("Gomb"), button);
    // A billentyű a Gyorsbillentyűk oldalon állítható (ott az ütközés-ellenőrzés); itt csak látszik.
    auto *key = new QLabel;
    key->setObjectName("micKey");
    auto showKey = [key] {
        const QString k = Shortcuts::instance().key(QStringLiteral("mic"));
        key->setText(k.isEmpty() ? TR("nincs") : Shortcuts::display(k));
    };
    showKey();
    connect(&Shortcuts::instance(), &Shortcuts::changed, key, showKey);
    auto *keyLink = new QPushButton(TR("Gyorsbillentyűk…"));
    connect(keyLink, &QPushButton::clicked, this, [this] { showPage(TR("Gyorsbillentyűk")); });
    auto *ptt = new QComboBox;
    ptt->addItem(TR("kapcsoló (be/ki)"), false);
    ptt->addItem(TR("nyomva tartva szól (push-to-talk)"), true);
    ptt->setCurrentIndex(s.value("mic/ptt", false).toBool() ? 1 : 0);
    auto *keyRow = new QHBoxLayout;
    keyRow->addWidget(key);
    keyRow->addWidget(keyLink);
    keyRow->addWidget(ptt);
    keyRow->addStretch(1);
    form->addRow(TR("Billentyű"), keyRow);
    form->addRow(TR("MIDI"), small(TR("Beállítások → MIDI → „Mikrofon (ON AIR): be / ki” (tanítható, mint a többi művelet)")));
    auto *duck = new QDoubleSpinBox;
    duck->setRange(-40, 0);
    duck->setDecimals(0);
    duck->setSuffix(TR(" dB"));
    duck->setValue(s.value("mic/duckDb", -12.0).toDouble());
    auto *ramp = new QSpinBox;
    ramp->setRange(0, 5000);
    ramp->setSingleStep(100);
    ramp->setSuffix(TR(" ms"));
    ramp->setValue(s.value("mic/rampMs", 400).toInt());
    auto *duckRow = new QHBoxLayout;
    duckRow->addWidget(duck);
    duckRow->addWidget(new QLabel(TR("úsztatás")));
    duckRow->addWidget(ramp);
    duckRow->addWidget(small(TR("(0 dB: nem halkít, csak jelez)")));
    duckRow->addStretch(1);
    form->addRow(TR("Zene halkítása"), duckRow);
    auto *autoOff = new QCheckBox(TR("automatikusan kikapcsol"));
    auto *autoMin = new QSpinBox;
    autoMin->setRange(1, 240);
    autoMin->setSuffix(TR(" perc"));
    const int am = s.value("mic/autoOffMin", 10).toInt();
    autoOff->setChecked(am > 0);
    autoMin->setValue(am > 0 ? am : 10);
    autoMin->setEnabled(am > 0);
    auto *offRow = new QHBoxLayout;
    offRow->addWidget(autoOff);
    offRow->addWidget(autoMin);
    offRow->addWidget(small(TR("után (ha bent felejtik)")));
    offRow->addStretch(1);
    form->addRow(TR("Biztonság"), offRow);
    auto *log = new QCheckBox(TR("a bekapcsolás ideje bekerül az adásnaplóba"));
    log->setChecked(s.value("mic/log", true).toBool());
    form->addRow(TR("Adásnapló"), log);
    form->addRow(TR("Webhook"), small(TR("A „Mikrofon be” és „Mikrofon ki” eseményre: Beállítások → Webhookok")));
    root->addLayout(form);
    root->addStretch(1);

    auto apply = [=] {
        QSettings st;
        st.setValue("mic/button", button->isChecked());
        st.setValue("mic/ptt", ptt->currentData().toBool());
        st.setValue("mic/duckDb", duck->value());
        st.setValue("mic/rampMs", ramp->value());
        st.setValue("mic/autoOffMin", autoOff->isChecked() ? autoMin->value() : 0);
        st.setValue("mic/log", log->isChecked());
        autoMin->setEnabled(autoOff->isChecked());
        main_->reloadMicSettings();
    };
    connect(button, &QCheckBox::toggled, this, apply);
    connect(ptt, &QComboBox::activated, this, apply);
    connect(duck, &QDoubleSpinBox::valueChanged, this, apply);
    connect(ramp, &QSpinBox::valueChanged, this, apply);
    connect(autoOff, &QCheckBox::toggled, this, apply);
    connect(autoMin, &QSpinBox::valueChanged, this, apply);
    connect(log, &QCheckBox::toggled, this, apply);
}
