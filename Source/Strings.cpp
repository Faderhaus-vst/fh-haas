// FH Haas: Wörterbuch Englisch/Deutsch (Schlüssel, Englisch, Deutsch). Anleitung: FH Kit\I18N.md.
#include "PbI18n.h"

const pb::i18n::Table& pb::i18n::pluginStrings()
{
    static const Table table {
        { "param.side",         "Side",           "Seite" },
        { "param.delay",        "Delay",          "Delay" },
        { "param.mix",          "Mix",            "Mix" },
        { "choice.side.left",   "Left",           "Links" },
        { "choice.side.right",  "Right",          "Rechts" },

        // Werks-Presets (Schlüssel = bisheriger deutscher Name)
        { "Klein",              "Small",          "Klein" },
        { "Mittel",             "Medium",         "Mittel" },
        { "Weit getrennt",      "Far Apart",      "Weit getrennt" },
        { "Extrem breit",       "Extra Wide",     "Extrem breit" },
    };
    return table;
}
