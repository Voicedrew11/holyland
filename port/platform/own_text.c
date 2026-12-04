/* Holyland's own words in the language played (port/include/port/own_text.h) */
#include "port/own_text.h"

#include <string.h>

#include "port/platform.h"

/* A word and its translations, in DiscLanguage's order from French (NULL: the English shown). Japanese only for the
   words the overlay draws: the game's font cannot draw it (own_text.h). */
typedef struct {
    const char *english;
    const char *other[DISC_LANGUAGE_COUNT - 1];
} OwnWord;

static const OwnWord own_words[] = {
    /* ---- the Item menu's categories (patches/game/ui.patch: use_category_names, use_category_texts) ---- */
    {"Consumables", {"Consommables", "Verbrauchsgüter", "Consumabili", "Consumibles", NULL}},
    {"Wands and Stones", {"Baguettes et pierres", "Stäbe und Steine", "Bacchette e pietre", "Varas y piedras", NULL}},
    {"Keys", {"Clés", "Schlüssel", "Chiavi", "Llaves", NULL}},
    {"Special Items", {"Objets spéciaux", "Besondere Dinge", "Oggetti speciali", "Objetos especiales", NULL}},
    {"Maps", {"Cartes", "Karten", "Mappe", "Mapas", NULL}},
    {"Arrows", {"Flèches", "Pfeile", "Frecce", "Flechas", NULL}},
    {"Other", {"Autres", "Sonstiges", "Altro", "Otros", NULL}},
    {"Herbs, waters, crystals and seeds, used up when used.",
     {"Herbes, eaux, cristaux et graines, épuisés à l'usage.",
      "Kräuter, Wasser, Kristalle und Samen, beim Benutzen verbraucht.",
      "Erbe, acque, cristalli e semi, consumati con l'uso.", "Hierbas, aguas, cristales y semillas, se gastan al usarlos.",
      NULL}},
    {"The wands of passage and the guide stones they lead to.",
     {"Les baguettes de passage et les pierres guides où elles mènent.",
      "Die Durchgangsstäbe und die Leitsteine, zu denen sie führen.",
      "Le bacchette di passaggio e le pietre guida a cui conducono.",
      "Las varas de paso y las piedras guía a las que llevan.", NULL}},
    {"Keys that open locked doors.",
     {"Des clés qui ouvrent les portes fermées.", "Schlüssel für verschlossene Türen.",
      "Chiavi che aprono le porte chiuse.", "Llaves que abren puertas cerradas.", NULL}},
    {"Icons, relics and other items used on things in the world.",
     {"Icônes, reliques et autres objets à utiliser dans le monde.",
      "Ikonen, Reliquien und andere Dinge, die an Orten benutzt werden.",
      "Icone, reliquie e altri oggetti da usare nel mondo.",
      "Iconos, reliquias y otros objetos que se usan en el mundo.", NULL}},
    {"Maps of the places you have been.",
     {"Les cartes des lieux visités.", "Karten der Orte, an denen du warst.", "Mappe dei luoghi visitati.",
      "Mapas de los lugares visitados.", NULL}},
    {"Arrows and bolts for bows and crossbows.",
     {"Flèches et carreaux pour arcs et arbalètes.", "Pfeile und Bolzen für Bögen und Armbrüste.",
      "Frecce e dardi per archi e balestre.", "Flechas y virotes para arcos y ballestas.", NULL}},
    {"Materials and curiosities.",
     {"Matériaux et curiosités.", "Materialien und Kuriositäten.", "Materiali e curiosità.",
      "Materiales y curiosidades.", NULL}},

    /* ---- the Smith's costs and changes (patches/game/ui.patch: Smith_InfoWord) ---- */
    {"Cost: ", {"Coût : ", "Kosten: ", "Costo: ", "Coste: ", NULL}},
    {" Gold", {" or", " Gold", " oro", " oro", NULL}},
    {"Becomes ", {"Devient ", "Wird zu ", "Diventa ", "Se convierte en ", NULL}},
    {"Condition ", {"État ", "Zustand ", "Stato ", "Estado ", NULL}},
    {" to 100", {" à 100", " auf 100", " a 100", " a 100", NULL}},
    {"Slash", {"Taille", "Hieb", "Taglio", "Corte", NULL}},
    {"Hit", {"Choc", "Schlag", "Colpo", "Golpe", NULL}},
    {"Stab", {"Estoc", "Stich", "Affondo", "Estocada", NULL}},
    {" to ", {" à ", " auf ", " a ", " a ", NULL}},
    {" (at 100 dura)", {" (à 100 d'état)", " (bei Zustand 100)", " (a stato 100)", " (con estado 100)", NULL}},

    /* ---- the extended stats over the menus (port/overlay/stats_menus.cpp) ---- */
    {"Poison", {"Poison", "Gift", "Veleno", "Veneno", "毒"}},
    {"Paralysis", {"Paralysie", "Lähmung", "Paralisi", "Parálisis", "麻痺"}},
    {"Darkness", {"Ténèbres", "Dunkelheit", "Oscurità", "Oscuridad", "暗闇"}},
    {"Curse", {"Malédiction", "Fluch", "Maledizione", "Maldición", "呪い"}},
    {"Slow", {"Lenteur", "Langsamkeit", "Lentezza", "Lentitud", "鈍足"}},
    {"Magic seal", {"Sceau magique", "Magiesiegel", "Sigillo magico", "Sello mágico", "魔封じ"}},
    {"%s %.0f s", {"%s %.0f s", "%s %.0f s", "%s %.0f s", "%s %.0f s", "%s %.0f秒"}},
    {"Next level", {"Niveau suivant", "Nächste Ebene", "Livello successivo", "Siguiente nivel", "次のレベル"}},
    {"%d exp%s", {"%d exp%s", "%d Exp%s", "%d esp%s", "%d exp%s", "%d 経験値%s"}},
    {"Next Physical", {"Physique suivant", "Nächste Stärke", "Fisico successivo", "Siguiente fuerza", "次の体力"}},
    {"Next Magical", {"Magie suivante", "Nächste Magie", "Magico successivo", "Siguiente magia", "次の魔力"}},
    {"%d hits", {"%d coups", "%d Treffer", "%d colpi", "%d golpes", "%d回"}},
    {"%d spells", {"%d sorts", "%d Zauber", "%d incantesimi", "%d hechizos", "%d回"}},
    {"%d / %d hits", {"%d / %d coups", "%d / %d Treffer", "%d / %d colpi", "%d / %d golpes", "%d / %d回"}},
    {"Weapon level %d", {"Niveau d'arme %d", "Waffenstufe %d", "Livello arma %d", "Nivel de arma %d", "武器レベル %d"}},
    {"Weapon level", {"Niveau d'arme", "Waffenstufe", "Livello arma", "Nivel de arma", "武器レベル"}},
    {"Weapon level 3", {"Niveau d'arme 3", "Waffenstufe 3", "Livello arma 3", "Nivel de arma 3", "武器レベル 3"}},
    {"3 (the most)", {"3 (le maximum)", "3 (das Höchste)", "3 (il massimo)", "3 (el máximo)", "3 (最大)"}},
    {"the most", {"le maximum", "das Höchste", "il massimo", "el máximo", "最大"}},
    {"Ailments", {"Maux", "Leiden", "Malanni", "Males", "状態異常"}},
    {"none", {"aucun", "keine", "nessuno", "ninguno", "なし"}},
    {"Guards", {"Protections", "Schutz", "Protezioni", "Defensas", "耐性"}},
    {"Weapon", {"Arme", "Waffe", "Arma", "Arma", "武器"}},
    {"Shield", {"Bouclier", "Schild", "Scudo", "Escudo", "盾"}},
    {"Head", {"Tête", "Kopf", "Testa", "Cabeza", "頭"}},
    {"Chest", {"Torse", "Brust", "Torso", "Torso", "胴"}},
    {"Hands", {"Mains", "Hände", "Mani", "Manos", "手"}},
    {"Legs", {"Jambes", "Beine", "Gambe", "Piernas", "脚"}},
    {"Ring", {"Anneau", "Ring", "Anello", "Anillo", "指輪"}},
    {"Wrist", {"Poignet", "Handgelenk", "Polso", "Muñeca", "手首"}},
    {"Neck", {"Cou", "Hals", "Collo", "Cuello", "首"}},
    {"Durability", {"Durabilité", "Haltbarkeit", "Durabilità", "Durabilidad", "耐久度"}},
    {"nothing worn wears", {"rien ne s'use", "nichts nutzt sich ab", "niente si consuma", "nada se desgasta",
                            "消耗なし"}},
    {"Effects", {"Effets", "Effekte", "Effetti", "Efectos", "効果"}},
    {"HP +1 every %.1f s", {"HP +1 toutes les %.1f s", "HP +1 alle %.1f s", "HP +1 ogni %.1f s", "HP +1 cada %.1f s",
                            "HP +1 / %.1f秒"}},
    {"HP -1 every %.1f s", {"HP -1 toutes les %.1f s", "HP -1 alle %.1f s", "HP -1 ogni %.1f s", "HP -1 cada %.1f s",
                            "HP -1 / %.1f秒"}},
    {"MP +1 every %.1f s", {"MP +1 toutes les %.1f s", "MP +1 alle %.1f s", "MP +1 ogni %.1f s", "MP +1 cada %.1f s",
                            "MP +1 / %.1f秒"}},
    {"MP -1 every %.1f s", {"MP -1 toutes les %.1f s", "MP -1 alle %.1f s", "MP -1 ogni %.1f s", "MP -1 cada %.1f s",
                            "MP -1 / %.1f秒"}},
};

#define OWN_WORD_COUNT (sizeof(own_words) / sizeof(own_words[0]))

const char *own_text_in(const char *english, DiscLanguage language) {
    if (english == NULL || language <= DISC_LANGUAGE_ENGLISH || language >= DISC_LANGUAGE_COUNT) {
        return english;
    }
    for (size_t i = 0; i < OWN_WORD_COUNT; i++) {
        if (strcmp(own_words[i].english, english) == 0) {
            const char *other = own_words[i].other[language - 1];
            return other != NULL ? other : english;
        }
    }
    return english;
}

/* The European sheets' cells past ASCII's (font_sheet.cpp's set at their top): ß, ¡, the capitals from 145, the small
   letters from 167, ¿ */
static const char european_capitals[] = "ÁÀÄÂÇÉÈÊËÍÌÏÎÑÓÒÖÔÚÙÜÛ";
static const char european_small[] = "áàäâçéèêëíìïîñóòöôúùüû";

/* The next character of UTF-8 text at *at, moved past it; '?' for a byte that starts none */
static unsigned next_character(const char **at) {
    const unsigned char *p = (const unsigned char *)*at;
    unsigned c = p[0];
    int length = c < 0x80 ? 1 : (c >> 5) == 0x6 ? 2 : (c >> 4) == 0xE ? 3 : (c >> 3) == 0x1E ? 4 : 0;

    if (length == 0) {
        (*at)++;
        return '?';
    }
    for (int k = 1; k < length; k++) {
        if ((p[k] & 0xC0) != 0x80) {
            *at += k;
            return '?';
        }
    }
    *at += length;
    if (length == 1) {
        return c;
    }
    c &= 0x7Fu >> length;
    for (int k = 1; k < length; k++) {
        c = (c << 6) | (p[k] & 0x3Fu);
    }
    return c;
}

/* The cell of a character among a list's (UTF-8, each 2 bytes); -1 when it is not there */
static int cell_among(unsigned c, const char *list, int first_cell) {
    const char *at = list;

    for (int n = 0; *at != '\0'; n++) {
        if (next_character(&at) == c) {
            return first_cell + n;
        }
    }
    return -1;
}

/* A character's half-width cell in the font; -1 when the font has none */
static int cell_of(unsigned c, OwnTextFont font) {
    if (c >= 0x20 && c < 0x7F) {
        return (int)c - 0x20;
    }
    if (font != OWN_TEXT_FONT_EUROPEAN) {
        return -1;
    }
    switch (c) {
    case 0xDF: return 134; /* ß */
    case 0xA1: return 135; /* ¡ */
    case 0xBF: return 189; /* ¿ */
    default: break;
    }
    int cell = cell_among(c, european_capitals, 145);
    return cell >= 0 ? cell : cell_among(c, european_small, 167);
}

static int drawable(const char *text, OwnTextFont font) {
    for (const char *at = text; *at != '\0';) {
        if (cell_of(next_character(&at), font) < 0) {
            return 0;
        }
    }
    return 1;
}

int own_glyphs_in(const char *english, DiscLanguage language, OwnTextFont font, unsigned short *out, int room) {
    const char *text = own_text_in(english, language);
    int n = 0;

    if (out == NULL || room <= 0) {
        return 0;
    }
    if (text == NULL) {
        text = "";
    }
    if (!drawable(text, font)) {
        text = english != NULL ? english : "";
    }
    for (const char *at = text; *at != '\0' && n + 1 < room;) {
        int cell = cell_of(next_character(&at), font);

        out[n++] = (unsigned short)(0x0800 | (cell >= 0 ? cell : '?' - 0x20));
    }
    out[n] = 0xFFFF;
    return n;
}

static OwnTextFont font_played(void) {
    const char *serial = port_disc_info()->serial;

    return serial != NULL && strcmp(serial, "SLES-50920") == 0 ? OWN_TEXT_FONT_EUROPEAN : OWN_TEXT_FONT_USA;
}

const char *port_own_text(const char *english) {
    return own_text_in(english, (DiscLanguage)port_disc_info()->language);
}

int port_own_glyphs(const char *english, unsigned short *out, int room) {
    return own_glyphs_in(english, (DiscLanguage)port_disc_info()->language, font_played(), out, room);
}
