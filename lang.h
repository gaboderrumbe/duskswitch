/* User interface text. The language follows the Windows display language; English otherwise.
 * To add a language: add a column to every row and its LANG_ code to lang_codes. */
#ifndef LANG_H
#define LANG_H

#include <windows.h>

enum {
    S_MANUAL, S_FIXED, S_LIGHT_AT, S_DARK_AT, S_SUN, S_CITY, S_LAT, S_LON, S_STARTUP,
    S_SWITCH, S_SAVE, S_STATUS, S_LIGHT, S_DARK, S_TODAY, S_NO_SUN, S_MENU_SWITCH,
    S_MENU_SETTINGS, S_MENU_EXIT, S_BAD_TIME, S_BAD_PLACE, S_COUNT
};

static const WORD lang_codes[] = { LANG_ENGLISH, LANG_SPANISH, LANG_PORTUGUESE, LANG_FRENCH, LANG_GERMAN, LANG_ITALIAN };
#define LANG_COUNT (sizeof lang_codes / sizeof lang_codes[0])

static const wchar_t *const text[S_COUNT][LANG_COUNT] = {
    [S_MANUAL] = { L"Manual", L"Manual", L"Manual", L"Manuel", L"Manuell", L"Manuale" },
    [S_FIXED] = { L"Fixed schedule", L"Horario fijo", L"Horário fixo", L"Horaire fixe", L"Fester Zeitplan",
                  L"Orario fisso" },
    [S_LIGHT_AT] = { L"Light at", L"Claro a las", L"Claro às", L"Clair à", L"Hell um", L"Chiaro alle" },
    [S_DARK_AT] = { L"Dark at", L"Oscuro a las", L"Escuro às", L"Sombre à", L"Dunkel um", L"Scuro alle" },
    [S_SUN] = { L"Sunrise and sunset", L"Amanecer y atardecer", L"Nascer e pôr do sol",
                L"Lever et coucher du soleil", L"Sonnenaufgang und -untergang", L"Alba e tramonto" },
    [S_CITY] = { L"City", L"Ciudad", L"Cidade", L"Ville", L"Stadt", L"Città" },
    [S_LAT] = { L"Latitude", L"Latitud", L"Latitude", L"Latitude", L"Breite", L"Latitudine" },
    [S_LON] = { L"Longitude", L"Longitud", L"Longitude", L"Longitude", L"Länge", L"Longitudine" },
    [S_STARTUP] = { L"Start with Windows (in the tray)", L"Iniciar con Windows (en la bandeja)",
                    L"Iniciar com o Windows (na bandeja)", L"Démarrer avec Windows (zone de notification)",
                    L"Mit Windows starten (im Infobereich)", L"Avvia con Windows (nell'area di notifica)" },
    [S_SWITCH] = { L"Switch now", L"Alternar ahora", L"Alternar agora", L"Basculer maintenant",
                   L"Jetzt umschalten", L"Alterna ora" },
    [S_SAVE] = { L"Save and apply", L"Guardar y aplicar", L"Salvar e aplicar", L"Enregistrer et appliquer",
                 L"Speichern und anwenden", L"Salva e applica" },
    [S_STATUS] = { L"Current theme: %ls.  Shortcut: Ctrl+Alt+T", L"Tema actual: %ls.  Atajo: Ctrl+Alt+T",
                   L"Tema atual: %ls.  Atalho: Ctrl+Alt+T", L"Thème actuel : %ls.  Raccourci : Ctrl+Alt+T",
                   L"Aktuelles Design: %ls.  Tastenkürzel: Strg+Alt+T",
                   L"Tema attuale: %ls.  Scorciatoia: Ctrl+Alt+T" },
    [S_LIGHT] = { L"light", L"claro", L"claro", L"clair", L"hell", L"chiaro" },
    [S_DARK] = { L"dark", L"oscuro", L"escuro", L"sombre", L"dunkel", L"scuro" },
    [S_TODAY] = { L"Today: sunrise %02d:%02d, sunset %02d:%02d.", L"Hoy: amanece %02d:%02d, atardece %02d:%02d.",
                  L"Hoje: nascer %02d:%02d, pôr do sol %02d:%02d.",
                  L"Aujourd'hui : lever %02d:%02d, coucher %02d:%02d.",
                  L"Heute: Aufgang %02d:%02d, Untergang %02d:%02d.", L"Oggi: alba %02d:%02d, tramonto %02d:%02d." },
    [S_NO_SUN] = { L"No sunrise or sunset today at this latitude.",
                   L"Hoy no hay amanecer o atardecer en esta latitud.",
                   L"Hoje não há nascer nem pôr do sol nesta latitude.",
                   L"Ni lever ni coucher du soleil aujourd'hui ici.",
                   L"Heute kein Sonnenauf- oder -untergang hier.",
                   L"Oggi non c'è alba né tramonto a questa latitudine." },
    [S_MENU_SWITCH] = { L"Switch light/dark", L"Alternar claro/oscuro", L"Alternar claro/escuro",
                        L"Basculer clair/sombre", L"Hell/Dunkel umschalten", L"Alterna chiaro/scuro" },
    [S_MENU_SETTINGS] = { L"Settings...", L"Configurar...", L"Configurar...", L"Paramètres...",
                          L"Einstellungen...", L"Impostazioni..." },
    [S_MENU_EXIT] = { L"Exit", L"Salir", L"Sair", L"Quitter", L"Beenden", L"Esci" },
    [S_BAD_TIME] = { L"Times go as HH:MM, in 24-hour format.", L"Las horas van como HH:MM, en formato de 24 horas.",
                     L"As horas vão como HH:MM, no formato de 24 horas.",
                     L"Les heures s'écrivent HH:MM, au format 24 heures.",
                     L"Uhrzeiten im Format HH:MM (24 Stunden).", L"Gli orari vanno come HH:MM, nel formato 24 ore." },
    [S_BAD_PLACE] = {
        L"Choose a city or enter latitude (-90 to 90) and longitude (-180 to 180).\nNorth and east are positive.",
        L"Elige una ciudad o escribe latitud (-90 a 90) y longitud (-180 a 180).\nNorte y este son positivos.",
        L"Escolha uma cidade ou digite latitude (-90 a 90) e longitude (-180 a 180).\nNorte e leste são positivos.",
        L"Choisissez une ville ou saisissez la latitude (-90 à 90) et la longitude (-180 à 180).\n"
        L"Le nord et l'est sont positifs.",
        L"Wählen Sie eine Stadt oder geben Sie Breite (-90 bis 90) und Länge (-180 bis 180) ein.\n"
        L"Nord und Ost sind positiv.",
        L"Scegli una città o inserisci latitudine (-90 a 90) e longitudine (-180 a 180).\n"
        L"Nord ed est sono positivi." },
};

static int lang;

static void lang_init(void)
{
    WORD primary = PRIMARYLANGID(GetUserDefaultUILanguage());
    for (size_t i = 0; i < LANG_COUNT; i++)
        if (lang_codes[i] == primary)
            lang = (int)i;
}

static const wchar_t *tr(int id)
{
    return text[id][lang];
}

#endif
