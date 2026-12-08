// Előadók szétválasztása: „A and B” vagy „A feat. B” két előadó, és az előadó-elválasztás mindkettőre külön számít.
// Ami egy előadó marad, azt „&” köti össze (például „Simon & Garfunkel”): az alapból nem elválasztó.
// Az elválasztók listája a beállításokban szóközzel tagolt (artist_separators); a betűvel kezdődőket csak egész
// szóként veszi (szóköz előttük és utánuk), és a „/” is csak szóközök között választ el (az AC/DC egy előadó); a „;” és a
// „,” szóköz nélkül is.
// Előadócsoportok (artist_groups): soronként egy csoport, a nevek „;”-vel elválasztva (például „Queen; Freddie Mercury;
// Brian May”). Egy csoport minden neve ugyanannak az előadónak számít az elválasztásnál: a zenekar és a tagjai szólóban.
#pragma once
#include <QHash>
#include <QVector>
#include <functional>
#include <QRegularExpression>
#include <QStringList>
#include <algorithm>

namespace artists {

inline QString defaultSeparators() { return QStringLiteral("and feat. feat ft. ft featuring vs. vs / ;"); }

inline QRegularExpression separatorPattern(const QString &separators)
{
    static QHash<QString, QRegularExpression> cache;
    if (auto it = cache.constFind(separators); it != cache.constEnd()) return *it;
    QStringList words, marks;
    for (const QString &s : separators.split(QLatin1Char(' '), Qt::SkipEmptyParts)) {
        const QString e = QRegularExpression::escape(s.toLower());
        (s == QLatin1String(";") || s == QLatin1String(",") ? marks : words) << e;
    }
    // A hosszabb elöl, hogy a „feat.” ne „feat”-ként illeszkedjen.
    auto byLen = [](const QString &a, const QString &b) { return a.size() > b.size(); };
    std::sort(words.begin(), words.end(), byLen);
    std::sort(marks.begin(), marks.end(), byLen);
    QStringList alts;
    if (!words.isEmpty()) alts << QStringLiteral("\\s+(?:%1)\\s+").arg(words.join(QLatin1Char('|')));
    if (!marks.isEmpty()) alts << QStringLiteral("\\s*(?:%1)\\s*").arg(marks.join(QLatin1Char('|')));
    QRegularExpression re(alts.isEmpty() ? QStringLiteral("(?!)") : alts.join(QLatin1Char('|')),
                          QRegularExpression::CaseInsensitiveOption | QRegularExpression::UseUnicodePropertiesOption);
    if (cache.size() > 16) cache.clear();
    cache.insert(separators, re);
    return re;
}

// Az előadócsoportok szövege → csoportonkénti nevek (kisbetűs, levágott; az egy nevet tartalmazó sor kimarad).
inline QVector<QStringList> parseGroups(const QString &text)
{
    QVector<QStringList> out;
    for (const QString &line : text.split(QLatin1Char('\n'), Qt::SkipEmptyParts)) {
        if (line.trimmed().startsWith(QLatin1Char('#'))) continue;
        QStringList names;
        for (const QString &n : line.split(QLatin1Char(';'), Qt::SkipEmptyParts)) {
            const QString t = n.simplified().toLower();
            if (!t.isEmpty() && !names.contains(t)) names << t;
        }
        if (names.size() > 1) out << names;
    }
    return out;
}

// név → a csoport képviselője (a csoport első neve). Az egymást átfedő csoportok egyesülnek.
inline QHash<QString, QString> groupMap(const QString &text)
{
    static QHash<QString, QHash<QString, QString>> cache;
    if (auto it = cache.constFind(text); it != cache.constEnd()) return *it;
    QHash<QString, QString> parent;
    std::function<QString(const QString &)> find = [&](const QString &x) {
        QString r = x;
        while (parent.contains(r) && parent.value(r) != r) r = parent.value(r);
        return r;
    };
    for (const QStringList &g : parseGroups(text)) {
        for (const QString &n : g)
            if (!parent.contains(n)) parent.insert(n, n);
        const QString root = find(g.first());
        for (const QString &n : g) {
            const QString r = find(n);
            if (r != root) parent[r] = root;
        }
    }
    QHash<QString, QString> map;
    for (auto it = parent.constBegin(); it != parent.constEnd(); ++it) map.insert(it.key(), find(it.key()));
    if (cache.size() > 16) cache.clear();
    cache.insert(text, map);
    return map;
}

// A kisbetűs, levágott előadónevek (üres előadó: üres lista). Ha vannak előadócsoportok, a csoport tagjai a csoport
// képviselőjeként szerepelnek (így a zenekar és a tagjai egy előadónak számítanak).
inline QStringList split(const QString &artist, const QString &separators, const QString &groups = QString())
{
    const QString a = artist.trimmed().toLower();
    if (a.isEmpty()) return {};
    QStringList out;
    for (const QString &part : a.split(separatorPattern(separators), Qt::SkipEmptyParts)) {
        const QString p = part.trimmed();
        if (!p.isEmpty() && !out.contains(p)) out << p;
    }
    if (out.isEmpty()) out << a;
    if (!groups.isEmpty()) {
        const QHash<QString, QString> map = groupMap(groups);
        QStringList mapped;
        for (const QString &n : out) {
            const QString m = map.value(n, n);
            if (!mapped.contains(m)) mapped << m;
        }
        out = mapped;
    }
    return out;
}

inline bool shareAny(const QStringList &a, const QStringList &b)
{
    for (const QString &x : a)
        if (b.contains(x)) return true;
    return false;
}

} // namespace artists
