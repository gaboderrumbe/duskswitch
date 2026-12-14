# duskswitch

[English](README.md)

Alterna el modo claro y oscuro de Windows 10/11. Es un único ejecutable nativo en C y Win32, de unos 110 KB,
sin instalador ni dependencias, que vive en la bandeja del sistema.

- Cambio manual desde el icono de la bandeja o con `duskswitch.exe /toggle`.
- Horario fijo, por ejemplo claro a las 07:00 y oscuro a las 19:00.
- Amanecer y atardecer, calculados en el propio equipo con el algoritmo de NOAA, a partir de un catálogo de
  unas 330 ciudades o de coordenadas escritas a mano. No se envía nada por la red. Los nombres de ciudades y
  países siguen el idioma de la interfaz, y la búsqueda encuentra una ciudad por su nombre en cualquiera de
  los idiomas disponibles, sin importar mayúsculas ni tildes.
- El icono de la bandeja muestra el tema actual, y su descripción emergente la hora del próximo cambio
  programado.
- Interfaz en inglés, español, portugués, francés, alemán e italiano, según el idioma de Windows.

## Uso

Abre `duskswitch.exe`, elige un modo y pulsa "Guardar y aplicar". Al cerrar la ventana sigue funcionando en
la bandeja; para salir del todo, clic derecho en el icono y "Salir". El botón "?" y "Acerca de" en el menú
de la bandeja resumen lo que sigue.

El cambio automático solo funciona mientras duskswitch está abierto, así que marca "Iniciar con Windows".
Eso añade `duskswitch.exe /tray` a `HKCU\Software\Microsoft\Windows\CurrentVersion\Run`; si mueves el
ejecutable, ábrelo una vez desde su nuevo lugar y la entrada se actualiza. En reposo usa unos 2 MB de
memoria privada.

La configuración se guarda en `duskswitch.ini`, junto al ejecutable, así que ponlo en una carpeta donde se
pueda escribir.

Puedes alternar a mano aunque el cambio automático esté activo; este vuelve a actuar en el siguiente
amanecer, atardecer u hora fija.

Para compilarlo, consulta el [README en inglés](README.md#building).

## Licencia

[MIT](LICENSE)
