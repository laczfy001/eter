#include "i18n.h"

#include <string_view>
#include <unordered_map>

struct I18nPair { const char *hu; const char *en; };
extern const I18nPair kEnglish[];
extern const int kEnglishCount;
extern const I18nPair kGerman[];
extern const int kGermanCount;
extern const I18nPair kDutch[];
extern const int kDutchCount;
extern const I18nPair kPortuguese[];
extern const int kPortugueseCount;

namespace i18n {

static QString current = QStringLiteral("hu");
static std::unordered_map<std::string_view, QString> &table()
{
    static std::unordered_map<std::string_view, QString> t;
    return t;
}

QStringList languages() { return {QStringLiteral("en"), QStringLiteral("de"), QStringLiteral("nl"), QStringLiteral("pt"), QStringLiteral("hu")}; }

QString languageName(const QString &code)
{
    if (code == QLatin1String("en")) return QStringLiteral("English");
    if (code == QLatin1String("de")) return QStringLiteral("Deutsch");
    if (code == QLatin1String("nl")) return QStringLiteral("Nederlands");
    if (code == QLatin1String("pt")) return QStringLiteral("Português (Brasil)");
    return QStringLiteral("Magyar");
}

void setLanguage(const QString &code)
{
    current = languages().contains(code) ? code : QStringLiteral("en");
    auto &t = table();
    t.clear();
    if (current != QLatin1String("hu")) {
        // A német, a holland és a portugál tábla az angolra épül: ami még nincs lefordítva, az angolul jelenik meg.
        t.reserve(static_cast<size_t>(kEnglishCount) * 2);
        auto fill = [&t](const I18nPair *pairs, int n) {
            for (int i = 0; i < n; ++i) t.insert_or_assign(pairs[i].hu, QString::fromUtf8(pairs[i].en));
        };
        fill(kEnglish, kEnglishCount);
        if (current == QLatin1String("de")) fill(kGerman, kGermanCount);
        if (current == QLatin1String("nl")) fill(kDutch, kDutchCount);
        if (current == QLatin1String("pt")) fill(kPortuguese, kPortugueseCount);
    }
    QLocale::setDefault(locale());
}

QString language() { return current; }

QString text(const char *hungarian)
{
    const auto &t = table();
    if (!t.empty()) {
        const auto it = t.find(std::string_view(hungarian));
        if (it != t.end()) return it->second;
    }
    return QString::fromUtf8(hungarian);
}

std::string textStd(const char *hungarian) { return text(hungarian).toStdString(); }

QLocale locale()
{
    if (current == QLatin1String("hu")) return QLocale(QLocale::Hungarian, QLocale::Hungary);
    if (current == QLatin1String("de")) return QLocale(QLocale::German, QLocale::Germany);
    if (current == QLatin1String("nl")) return QLocale(QLocale::Dutch, QLocale::Netherlands);
    if (current == QLatin1String("pt")) return QLocale(QLocale::Portuguese, QLocale::Brazil);
    return QLocale(QLocale::English, QLocale::UnitedKingdom);
}

} // namespace i18n
