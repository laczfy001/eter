# Translation workflow (Weblate)

Éter has two Weblate components. The desktop app and both PHP website modules use separate catalogs; the WordPress plugin and standalone Éter Web share one catalog so their public wording stays consistent.

## Set up the Weblate project

Connect Weblate to this Git repository and create a project with these components. For each, use **JSON file** as the file format, **English (`en`)** as the source language, and leave the template unset.

| Component | File mask | Source file |
|---|---|---|
| Éter desktop | `i18n/*.json` | `i18n/en.json` |
| Éter websites | `i18n/web/*.json` | `i18n/web/en.json` |

Use standard locale codes for new translations. Desktop supports language codes such as `fr` and regional codes such as `pt_BR`; the website catalog should use WordPress locale codes such as `fr_FR` and `pt_BR` so WordPress can load the generated `.mo` file.

Give Weblate permission to commit or open pull requests against this repository. Translation changes should modify the JSON catalogs only. The generated C++, PHP, PO and MO files are not translation sources.

## How the catalogs work

### Desktop

`i18n/en.json` contains the English text shown for each Hungarian source string. The Hungarian text is the stable JSON key because the C++ UI calls `TR("Hungarian text")`; keep keys unchanged and translate only values. Values are ordinary text, not C++-escaped strings. `i18n/hu.json` is the Hungarian catalog; missing target values fall back to the English source value.

The app's language picker is built from the available `i18n/*.json` files. CMake runs `scripts/gen_i18n.py` automatically and compiles the resulting table, so new languages do not require C++ or build-file edits.

### WordPress and standalone Éter Web

`i18n/web/en.json` maps English source messages to themselves. Files such as `i18n/web/nl_NL.json` contain the translations, keyed by the exact English source message. The same catalog feeds the WordPress plugin and the standalone PHP module.

The packaging scripts run `scripts/gen_wp_i18n.py` to generate WordPress `.mo` and `.l10n.php` files plus the standalone module's PHP catalogs. The available languages are detected from those generated catalogs. The WordPress plugin also retains its **The site's language** option.

## Translating safely

- Translate values, never JSON keys. Keep every source key unchanged so updates remain linked to the original message.
- Preserve format placeholders exactly, including Qt placeholders such as `%1` and `%2`, and PHP placeholders such as `%s`, `%d` and `%1$s`; change their order only when the target language requires it.
- Keep markup, shortcode names, CSS classes, URLs, code samples, and literal option names intact. Translate the surrounding explanation, not the technical token.
- Use natural wording and punctuation for the target language. Product names such as Éter, Éter Radio, and Éter Web remain unchanged.
- If a message needs context, add a translator comment in the Weblate entry rather than changing its key.
- Leave an untranslated value empty to use the English fallback. Do not remove the key.

## Adding or checking translations locally

After editing or pulling catalogs:

```sh
python3 scripts/gen_i18n.py build/i18n_languages.cpp
python3 scripts/gen_wp_i18n.py
```

The first command validates and generates the desktop translation table; a normal CMake build runs it automatically. The second regenerates the PHP/WordPress outputs and is also run automatically when building either website package. Check that the generated files contain the expected locale and that the app's language picker or the website language setting offers it.

When adding new translatable UI text, use `TR("Hungarian source text")` in desktop C++ and add the English value to `i18n/en.json`. For the PHP modules, use the existing translation helper or WordPress gettext functions and add the English source message to `i18n/web/en.json`. Update each catalog through Weblate; never edit generated files by hand.
