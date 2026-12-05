#include "i18n.h"

#include <algorithm>
#include <string_view>
#include <unordered_map>

struct I18nPair { const char *language; const char *hu; const char *text; };
extern const I18nPair kTranslations[];
extern const int kTranslationCount;
extern const char *kLanguageCodes[];
extern const int kLanguageCount;

namespace i18n {

static QString selectedLanguage = QStringLiteral("en");
static std::unordered_map<std::string_view, QString> &table()
{
    static std::unordered_map<std::string_view, QString> t;
    return t;
}

void setLanguage(const QString &code)
{
    const bool available = std::any_of(kLanguageCodes, kLanguageCodes + kLanguageCount,
                                       [&code](const char *candidate) { return code == QLatin1String(candidate); });
    selectedLanguage = available ? code : QStringLiteral("en");
    auto &t = table();
    t.clear();
    t.reserve(static_cast<size_t>(kTranslationCount / kLanguageCount) * 2);
    for (int i = 0; i < kTranslationCount; ++i) {
        if (selectedLanguage == QLatin1String(kTranslations[i].language)) {
            t.emplace(kTranslations[i].hu, QString::fromUtf8(kTranslations[i].text));
        }
    }
    QLocale::setDefault(locale());
}

QStringList languages()
{
    QStringList result;
    result.reserve(kLanguageCount);
    for (int i = 0; i < kLanguageCount; ++i) result.append(QString::fromLatin1(kLanguageCodes[i]));
    return result;
}

QString languageName(const QString &code)
{
    QString name = QLocale(code).nativeLanguageName();
    if (!name.isEmpty()) name[0] = name[0].toUpper();
    return name.isEmpty() ? code : name;
}

QString language() { return selectedLanguage; }

QString text(const char *hungarian)
{
    const auto &t = table();
    const auto it = t.find(std::string_view(hungarian));
    if (it != t.end()) return it->second;
    return QString::fromUtf8(hungarian);
}

std::string textStd(const char *hungarian) { return text(hungarian).toStdString(); }

QLocale locale()
{
    return selectedLanguage == QLatin1String("en")
        ? QLocale(QLocale::English, QLocale::UnitedKingdom)
        : QLocale(selectedLanguage);
}

} // namespace i18n
