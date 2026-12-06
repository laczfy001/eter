#include "ListImportDialog.h"

#include "db/Database.h"
#include "i18n.h"

#include <QCheckBox>
#include <QComboBox>
#include <QFile>
#include <QFileDialog>
#include <QFileInfo>
#include <QHeaderView>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QLabel>
#include <QLineEdit>
#include <QPushButton>
#include <QSettings>
#include <QTableWidget>
#include <QVBoxLayout>

using namespace listimp;

ListImportDialog::ListImportDialog(Database *db, QWidget *parent) : QDialog(parent), db_(db)
{
    setWindowTitle(TR("Hangtár importálása listából"));
    resize(900, 640);
    auto *root = new QVBoxLayout(this);
    root->setContentsMargins(18, 16, 18, 14);
    root->setSpacing(10);

    auto *title = new QLabel(TR("Lista importálása (CSV, TXT, M3U)"));
    title->setObjectName("panelTitle");
    root->addWidget(title);

    auto *fileRow = new QHBoxLayout;
    fileEdit_ = new QLineEdit;
    fileEdit_->setReadOnly(true);
    fileEdit_->setAccessibleName(TR("A lista fájlja"));
    auto *browse = new QPushButton(TR("Tallózás…"));
    fileRow->addWidget(fileEdit_, 1);
    fileRow->addWidget(browse);
    root->addLayout(fileRow);

    info_ = new QLabel;
    info_->setWordWrap(true);
    root->addWidget(info_);

    auto *optRow = new QHBoxLayout;
    optRow->addWidget(new QLabel(TR("Az egyszerű számok")));
    unit_ = new QComboBox;
    unit_->addItem(TR("másodpercek (11.1 = 11,1 mp)"), 0);
    unit_->addItem(TR("ezredmásodpercek"), 1);
    optRow->addWidget(unit_);
    optRow->addSpacing(12);
    introRel_ = new QCheckBox(TR("Az intro a kezdőponttól (cue) számított hossz"));
    introRel_->setToolTip(TR("A StationPlaylist így tárolja: az Intro a Cue után mért hossz, nem a fájl elejétől mért pont."));
    optRow->addWidget(introRel_);
    optRow->addStretch(1);
    root->addLayout(optRow);

    auto *pathRow = new QHBoxLayout;
    pathRow->addWidget(new QLabel(TR("Útvonal-csere:")));
    from_ = new QLineEdit;
    from_->setPlaceholderText(TR("a listában (pl. D:\\MP3-DATA)"));
    to_ = new QLineEdit;
    to_->setPlaceholderText(TR("ezen a gépen (pl. /home/zene)"));
    auto *browseTo = new QPushButton(TR("Mappa…"));
    pathRow->addWidget(from_, 1);
    pathRow->addWidget(new QLabel(QStringLiteral("→")));
    pathRow->addWidget(to_, 1);
    pathRow->addWidget(browseTo);
    root->addLayout(pathRow);

    auto *exRow = new QHBoxLayout;
    exRow->addWidget(new QLabel(TR("A hangtárban már szereplő elemeknél")));
    existing_ = new QComboBox;
    existing_->addItem(TR("kihagyás (a meglévő adatok maradnak)"), 0);
    existing_->addItem(TR("frissítés a lista adataival"), 1);
    exRow->addWidget(existing_);
    exRow->addStretch(1);
    root->addLayout(exRow);

    hint_ = new QLabel(TR("Az oszlopok fölötti listákból válaszd ki, melyik oszlop mit jelent. A hiányzó fájlokat nem importáljuk, "
                          "de a végén kilistázzuk őket. A kategóriát a következő ablakban választod ki; ha a lista tartalmaz "
                          "kategória oszlopot, az azonos nevű hangtári kategóriába kerül az elem."));
    hint_->setObjectName("small");
    hint_->setWordWrap(true);
    root->addWidget(hint_);

    preview_ = new QTableWidget;
    preview_->setEditTriggers(QAbstractItemView::NoEditTriggers);
    preview_->setSelectionMode(QAbstractItemView::NoSelection);
    preview_->horizontalHeader()->setSectionResizeMode(QHeaderView::Interactive);
    preview_->horizontalHeader()->setDefaultSectionSize(130);
    preview_->setAccessibleName(TR("A lista előnézete"));
    root->addWidget(preview_, 1);

    auto *buttons = new QHBoxLayout;
    auto *cancel = new QPushButton(TR("Mégse"));
    go_ = new QPushButton(TR("Tovább az importáláshoz"));
    go_->setProperty("accent", true);
    go_->setDefault(true);
    go_->setEnabled(false);
    buttons->addStretch(1);
    buttons->addWidget(cancel);
    buttons->addWidget(go_);
    root->addLayout(buttons);

    connect(browse, &QPushButton::clicked, this, &ListImportDialog::browseForList);
    connect(browseTo, &QPushButton::clicked, this, [this] {
        const QString d = QFileDialog::getExistingDirectory(this, TR("A zenék mappája ezen a gépen"), to_->text());
        if (!d.isEmpty()) to_->setText(d);
    });
    connect(cancel, &QPushButton::clicked, this, &QDialog::reject);
    connect(go_, &QPushButton::clicked, this, [this] {
        saveSettings();
        const QVector<Record> recs = records(table_, options());
        emit importRequested(recs, updateExisting());
        accept();
    });
    for (QLineEdit *e : {from_, to_}) connect(e, &QLineEdit::textChanged, this, &ListImportDialog::refreshInfo);
    connect(unit_, &QComboBox::currentIndexChanged, this, &ListImportDialog::refreshInfo);
    connect(introRel_, &QCheckBox::toggled, this, &ListImportDialog::refreshInfo);
}

void ListImportDialog::browseForList()
{
    const QString f = QFileDialog::getOpenFileName(this, TR("Lista megnyitása"), QSettings().value("ui/lastDir").toString(),
                                                   TR("Listák (*.csv *.tsv *.txt *.m3u *.m3u8);;Minden fájl (*)"));
    if (f.isEmpty()) return;
    QSettings().setValue("ui/lastDir", QFileInfo(f).absolutePath());
    load(f);
}

bool ListImportDialog::updateExisting() const { return existing_->currentData().toInt() == 1; }

void ListImportDialog::setPathMap(const QString &from, const QString &to)
{
    from_->setText(from);
    to_->setText(to);
}

QString ListImportDialog::key() const { return table_.header.join(QLatin1Char('\x1f')); }

Options ListImportDialog::options() const
{
    Options o;
    for (QComboBox *c : maps_) o.map << c->currentData().toInt();
    o.introFromCue = introRel_->isChecked();
    o.millis = unit_->currentData().toInt() == 1;
    o.pathFrom = from_->text();
    o.pathTo = to_->text();
    return o;
}

bool ListImportDialog::load(const QString &path)
{
    QFile f(path);
    if (!f.open(QIODevice::ReadOnly)) {
        info_->setText(TR("A fájl nem nyitható meg: %1").arg(f.errorString()));
        return false;
    }
    file_ = path;
    table_ = parse(f.readAll(), path);
    fileEdit_->setText(path);
    introRel_->setChecked(looksLikeSpl(table_));
    rebuildPreview();
    loadSettings();
    refreshInfo();
    return true;
}

void ListImportDialog::rebuildPreview()
{
    const int cols = table_.header.size();
    const int shown = std::min<int>(8, table_.rows.size());
    preview_->clear();
    maps_.clear();
    preview_->setColumnCount(cols);
    preview_->setRowCount(shown + 1);
    preview_->setHorizontalHeaderLabels(table_.header);
    preview_->verticalHeader()->setVisible(false);
    const QVector<int> guess = autoMap(table_);
    preview_->setRowHeight(0, 34);
    for (int c = 0; c < cols; ++c) {
        auto *combo = new QComboBox;
        combo->setAccessibleName(TR("Oszlop jelentése: %1").arg(table_.header[c]));
        for (int f = 0; f < FieldCount; ++f) combo->addItem(fieldName(f), f);
        combo->setCurrentIndex(std::max(0, combo->findData(guess.value(c))));
        connect(combo, &QComboBox::currentIndexChanged, this, &ListImportDialog::refreshInfo);
        preview_->setCellWidget(0, c, combo);
        maps_ << combo;
        for (int r = 0; r < shown; ++r)
            preview_->setItem(r + 1, c, new QTableWidgetItem(table_.rows[r].value(c)));
    }
    preview_->resizeColumnsToContents();
    for (int c = 0; c < cols; ++c) preview_->setColumnWidth(c, std::clamp(preview_->columnWidth(c), 130, 320));
}

void ListImportDialog::refreshInfo()
{
    if (table_.rows.isEmpty() && table_.header.isEmpty()) {
        go_->setEnabled(false);
        return;
    }
    const Options o = options();
    const QVector<Record> recs = records(table_, o);
    // Minta: az első sorok fájljai megvannak-e (hálózati meghajtón az összes ellenőrzése lassú lenne).
    int sample = 0, found = 0;
    for (const Record &r : recs) {
        if (++sample > 40) break;
        found += QFileInfo::exists(r.path);
    }
    --sample;
    sample = std::min<int>(sample, recs.size());
    const QString fmt = table_.format == QLatin1String("csv")
                            ? TR("CSV (elválasztó: %1)").arg(table_.delimiter == '\t' ? TR("tabulátor") : QString(table_.delimiter))
                            : table_.format == QLatin1String("m3u") ? QStringLiteral("M3U") : TR("szöveges lista");
    QString text = TR("%1 · %2 sor · kódolás: %3").arg(fmt, QString::number(table_.rows.size()), table_.encoding);
    if (o.map.indexOf(Path) < 0) {
        text += TR(" — Jelöld meg a „Fájl útvonala” oszlopot.");
    } else if (sample > 0) {
        text += TR(" — a minta %1 sorából %2 fájl megvan ezen a gépen.").arg(sample).arg(found);
        if (found == 0) text += TR(" Add meg az útvonal-cserét.");
    }
    info_->setText(text);
    go_->setEnabled(o.map.indexOf(Path) >= 0 && !recs.isEmpty());
}

void ListImportDialog::saveSettings() const
{
    QJsonObject all = QJsonDocument::fromJson(db_->setting("list_import_maps", "{}").toUtf8()).object();
    QJsonArray map;
    for (QComboBox *c : maps_) map << c->currentData().toInt();
    all.insert(key(), QJsonObject{{"map", map}, {"introRel", introRel_->isChecked()}, {"millis", unit_->currentData().toInt()},
                                  {"from", from_->text()}, {"to", to_->text()}, {"update", existing_->currentData().toInt()}});
    db_->setSetting("list_import_maps", QString::fromUtf8(QJsonDocument(all).toJson(QJsonDocument::Compact)));
}

void ListImportDialog::loadSettings()
{
    // Ugyanolyan fejlécű listához (például a következő StationPlaylist-exporthoz) az előző beállítások.
    const QJsonObject all = QJsonDocument::fromJson(db_->setting("list_import_maps", "{}").toUtf8()).object();
    const QJsonObject s = all.value(key()).toObject();
    if (s.isEmpty()) return;
    const QJsonArray map = s.value("map").toArray();
    for (int i = 0; i < maps_.size() && i < map.size(); ++i) maps_[i]->setCurrentIndex(std::max(0, maps_[i]->findData(map[i].toInt())));
    introRel_->setChecked(s.value("introRel").toBool());
    unit_->setCurrentIndex(std::max(0, unit_->findData(s.value("millis").toInt())));
    from_->setText(s.value("from").toString());
    to_->setText(s.value("to").toString());
    existing_->setCurrentIndex(std::max(0, existing_->findData(s.value("update").toInt())));
}
