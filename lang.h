/* User interface text. The language follows the Windows display language; English otherwise.
 * To add a language: add a column to every row and its LANG_ code to lang_codes. */
#ifndef LANG_H
#define LANG_H

#include <windows.h>

enum {
    S_MANUAL, S_FIXED, S_LIGHT_AT, S_DARK_AT, S_SUN, S_CITY, S_LAT, S_LON, S_STARTUP,
    S_SWITCH, S_SAVE, S_STATUS, S_LIGHT, S_DARK, S_TODAY, S_NO_SUN, S_MENU_SWITCH,
    S_MENU_SETTINGS, S_MENU_ABOUT, S_MENU_EXIT, S_BAD_TIME, S_BAD_PLACE, S_ABOUT, S_COUNT
};

static const WORD lang_codes[] = { LANG_ENGLISH, LANG_SPANISH, LANG_PORTUGUESE, LANG_FRENCH, LANG_GERMAN, LANG_ITALIAN };
#define LANG_COUNT (sizeof lang_codes / sizeof lang_codes[0])
static const wchar_t *const lang_tags[LANG_COUNT] = { L"en", L"es", L"pt", L"fr", L"de", L"it" };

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
    [S_MENU_ABOUT] = { L"About...", L"Acerca de...", L"Sobre...", L"À propos...", L"Info...", L"Informazioni..." },
    [S_ABOUT] = {
        L"Switches Windows between light and dark mode.\n\n"
        L"\x2022 Automatic switching only works while DuskSwitch is running in the notification area, so starting it "
        L"with Windows is recommended. It uses about 2 MB of memory.\n"
        L"\x2022 Sunrise and sunset are computed on this computer. DuskSwitch sends nothing over the network.\n"
        L"\x2022 Settings are saved in duskswitch.ini, next to the program.\n"
        L"\x2022 Ctrl+Alt+T switches the theme at any time.\n\n"
        L"MIT license",
        L"Alterna Windows entre el modo claro y el oscuro.\n\n"
        L"\x2022 El cambio automático solo funciona mientras DuskSwitch está abierto en la bandeja, así que conviene "
        L"iniciarlo con Windows. Usa unos 2 MB de memoria.\n"
        L"\x2022 El amanecer y el atardecer se calculan en este equipo. DuskSwitch no envía nada por la red.\n"
        L"\x2022 La configuración se guarda en duskswitch.ini, junto al programa.\n"
        L"\x2022 Ctrl+Alt+T alterna el tema en cualquier momento.\n\n"
        L"Licencia MIT",
        L"Alterna o Windows entre o modo claro e o escuro.\n\n"
        L"\x2022 A troca automática só funciona enquanto o DuskSwitch está aberto na bandeja, por isso é recomendável "
        L"iniciá-lo com o Windows. Usa cerca de 2 MB de memória.\n"
        L"\x2022 O nascer e o pôr do sol são calculados neste computador. O DuskSwitch não envia nada pela rede.\n"
        L"\x2022 As configurações ficam em duskswitch.ini, junto ao programa.\n"
        L"\x2022 Ctrl+Alt+T alterna o tema a qualquer momento.\n\n"
        L"Licença MIT",
        L"Bascule Windows entre le mode clair et le mode sombre.\n\n"
        L"\x2022 Le changement automatique ne fonctionne que si DuskSwitch est ouvert dans la zone de notification ; il est donc "
        L"conseillé de le démarrer avec Windows. Il utilise environ 2 Mo de mémoire.\n"
        L"\x2022 Le lever et le coucher du soleil sont calculés sur cet ordinateur. DuskSwitch n'envoie rien "
        L"sur le réseau.\n"
        L"\x2022 Les paramètres sont enregistrés dans duskswitch.ini, à côté du programme.\n"
        L"\x2022 Ctrl+Alt+T bascule le thème à tout moment.\n\n"
        L"Licence MIT",
        L"Schaltet Windows zwischen hellem und dunklem Modus um.\n\n"
        L"\x2022 Die automatische Umschaltung funktioniert nur, solange DuskSwitch im Infobereich läuft; daher empfiehlt es sich, "
        L"es mit Windows zu starten. Es belegt etwa 2 MB Arbeitsspeicher.\n"
        L"\x2022 Sonnenauf- und -untergang werden auf diesem Computer berechnet. DuskSwitch sendet nichts über "
        L"das Netzwerk.\n"
        L"\x2022 Die Einstellungen werden in duskswitch.ini neben dem Programm gespeichert.\n"
        L"\x2022 Strg+Alt+T schaltet das Design jederzeit um.\n\n"
        L"MIT-Lizenz",
        L"Alterna Windows tra la modalità chiara e quella scura.\n\n"
        L"\x2022 Il cambio automatico funziona solo mentre DuskSwitch è aperto nell'area di notifica, quindi è consigliabile "
        L"avviarlo con Windows. Usa circa 2 MB di memoria.\n"
        L"\x2022 L'alba e il tramonto vengono calcolati su questo computer. DuskSwitch non invia nulla in rete.\n"
        L"\x2022 Le impostazioni vengono salvate in duskswitch.ini, accanto al programma.\n"
        L"\x2022 Ctrl+Alt+T alterna il tema in qualsiasi momento.\n\n"
        L"Licenza MIT" },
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
