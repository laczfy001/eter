// Frissítés-kezelő: az állapotsor jelzése és a kiadás ablaka (UpdateCheck: a GitHub lekérdezése).
#include "ui/MainWindow.h"

#include "i18n.h"
#include "net/UpdateCheck.h"

#include <QBoxLayout>
#include <QCoreApplication>
#include <QDesktopServices>
#include <QDialog>
#include <QHBoxLayout>
#include <QLabel>
#include <QPushButton>
#include <QStatusBar>
#include <QTextBrowser>
#include <QToolButton>
#include <QUrl>
#include <QVBoxLayout>

void MainWindow::setupUpdates()
{
    update_ = new UpdateCheck(this);
    updateBtn_ = new QToolButton;
    updateBtn_->setObjectName("updateNotice");
    updateBtn_->setAutoRaise(true);
    updateBtn_->setFocusPolicy(Qt::NoFocus);
    updateBtn_->setCursor(Qt::PointingHandCursor);
    // Pirulát formájú jelző a fülsorban, közvetlenül a STREAM jelző mellett (ahol a program állapotát nézik).
    updateBtn_->setStyleSheet(QStringLiteral("QToolButton#updateNotice { color: #ffd88a; background: #2a210c; border: 1px solid #5a4417;"
                                             " border-radius: 10px; padding: 2px 10px; font-size: 11px; font-weight: 600; }"));
    updateBtn_->hide();
    connect(updateBtn_, &QToolButton::clicked, this, &MainWindow::showUpdateDialog);
    if (streamBadge_ && streamBadge_->parentWidget() && streamBadge_->parentWidget()->layout()) {
        auto *tabs = qobject_cast<QBoxLayout *>(streamBadge_->parentWidget()->layout());
        const int at = tabs ? tabs->indexOf(streamBadge_) : -1;
        if (at >= 0) tabs->insertWidget(at + 1, updateBtn_);
        else statusBar()->insertPermanentWidget(0, updateBtn_);
    } else {
        statusBar()->insertPermanentWidget(0, updateBtn_);
    }
    connect(update_, &UpdateCheck::updateAvailable, this, [this](const UpdateCheck::Release &r) {
        updateBtn_->setText(QStringLiteral("↓ ") + r.version);      // rövid, hogy a fülsor többi eleme elférjen mellette
        updateBtn_->setToolTip(TR("Új verzió érhető el: %1. Kattints a részletekért és a letöltésért.").arg(r.version));
        updateBtn_->show();
    });
    update_->start();
}

void MainWindow::showUpdateDialog()
{
    if (!update_ || !update_->hasUpdate()) return;
    const UpdateCheck::Release r = update_->latest();
    auto *dlg = new QDialog(this);
    dlg->setAttribute(Qt::WA_DeleteOnClose);
    dlg->setObjectName("updateDialog");
    dlg->setWindowTitle(TR("Frissítés – Éter"));
    dlg->resize(640, 480);
    auto *v = new QVBoxLayout(dlg);
    v->setContentsMargins(20, 16, 20, 14);
    v->setSpacing(10);
    auto *title = new QLabel(TR("Új verzió: %1").arg(r.version) + (r.prerelease ? TR(" (előzetes kiadás)") : QString()));
    title->setObjectName("panelTitle");
    QFont f = title->font();
    f.setPixelSize(20);
    f.setWeight(QFont::DemiBold);
    title->setFont(f);
    v->addWidget(title);
    auto *sub = new QLabel(TR("most ez fut: %1 · kiadva: %2")
                               .arg(QCoreApplication::applicationVersion(),
                                    r.published.isValid() ? i18n::locale().toString(r.published.date(), QLocale::LongFormat) : TR("–")));
    sub->setObjectName("small");
    v->addWidget(sub);
    auto *notes = new QTextBrowser;
    notes->setObjectName("updateNotes");
    notes->setOpenExternalLinks(true);
    QString md = r.notes.trimmed().isEmpty() ? TR("(a kiadáshoz nincs leírás)") : r.notes;
    if (!r.assets.isEmpty()) md += QStringLiteral("\n\n---\n\n") + TR("Letölthető: %1").arg(r.assets.join(QStringLiteral(" · ")));
    notes->setMarkdown(md);
    v->addWidget(notes, 1);
    auto *hint = new QLabel(TR("A letöltés a böngészőben nyílik meg. A frissítéshez zárd be az Étert (adás után), és cseréld le a "
                               "program mappáját; a beállítások és az adatbázis megmaradnak."));
    hint->setObjectName("small");
    hint->setWordWrap(true);
    v->addWidget(hint);
    auto *buttons = new QHBoxLayout;
    auto *skip = new QPushButton(TR("Erről a verzióról ne szólj"));
    auto *later = new QPushButton(TR("Később"));
    auto *download = new QPushButton(TR("Letöltés"));
    download->setProperty("accent", true);
    download->setDefault(true);
    buttons->addWidget(skip);
    buttons->addStretch(1);
    buttons->addWidget(later);
    buttons->addWidget(download);
    v->addLayout(buttons);
    connect(skip, &QPushButton::clicked, dlg, [this, dlg, ver = r.version] {
        UpdateCheck::setSkippedVersion(ver);
        updateBtn_->hide();
        dlg->close();
    });
    connect(later, &QPushButton::clicked, dlg, &QDialog::close);
    connect(download, &QPushButton::clicked, dlg, [dlg] {
        // A letöltés a weboldal Releases részén nyílik meg (rögzített cím: a kiadás-fájl nem írhatja át).
        QDesktopServices::openUrl(QUrl(QStringLiteral("https://eter.co.hu/#releases")));
        dlg->close();
    });
    dlg->show();
    dlg->raise();
    dlg->activateWindow();
}
