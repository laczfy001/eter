// Nyelvkezelés. A felület szövegei magyarul vannak a forrásban; a fordítótáblák az i18n/*.json
// fájlokból generálódnak.
// A nyelv a program indulásakor dől el; váltás után újra kell indítani.
#pragma once
#include <QLocale>
#include <QString>
#include <QStringList>
#include <string>

namespace i18n {
void setLanguage(const QString &code);
QStringList languages();
QString languageName(const QString &code);
QString language();
QString text(const char *hungarian);
std::string textStd(const char *hungarian);
QLocale locale();
}

#define TR(s) i18n::text(s)
