<?php
// The plugin's language (Settings → Éter Radio): English by default, any installed translation, or the site's language.
// English is the source text, so it needs no file. For "auto" WordPress loads the file for the site's (or the admin
// user's) language when it is first needed.

namespace Eter\Radio;

if (!defined('ABSPATH')) {
    exit;
}

class I18n
{
    const DOMAIN = 'eter-radio';

    public static function load()
    {
        $lang = Settings::all()['language'];
        if ($lang === 'auto') {
            load_plugin_textdomain(self::DOMAIN, false, dirname(plugin_basename(ETER_RADIO_FILE)) . '/languages');
        } elseif ($lang !== 'en_US') {
            // Loaded for the current locale (the site's, or in the admin the user's), so it is the one that gets used.
            load_textdomain(self::DOMAIN, ETER_RADIO_DIR . 'languages/eter-radio-' . $lang . '.mo', determine_locale());
        }
    }

    // With a fixed language WordPress must not load another translation of the plugin on its own (just in time, by
    // the site's language).
    public static function hooks()
    {
        add_filter('override_load_textdomain', function ($override, $domain, $mofile) {
            if ($domain !== self::DOMAIN) {
                return $override;
            }
            $lang = Settings::all()['language'];
            if ($lang === 'auto') {
                return $override;
            }
            return $lang === 'en_US' || basename((string) $mofile) !== 'eter-radio-' . $lang . '.mo' ? true : $override;
        }, 10, 3);
    }
}
