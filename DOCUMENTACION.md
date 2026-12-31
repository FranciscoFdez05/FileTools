# Documentación de FileTools

Este documento detalla cómo funciona FileTools por dentro y todas sus opciones. Para empezar a usarlo, lee el [README](README.md). [Read in English](DOCUMENTATION.en.md).

- [Arquitectura](#arquitectura)
- [Estructura del proyecto](#estructura-del-proyecto)
- [Cómo funciona cada parte](#cómo-funciona-cada-parte)
- [Configuración](#configuración)
- [Línea de comandos](#línea-de-comandos)
- [Servidor de envío](#servidor-de-envío)
- [Compilación](#compilación)
- [Pruebas](#pruebas)
- [Publicar una versión](#publicar-una-versión)
- [Iconos y recursos](#iconos-y-recursos)

## Arquitectura

FileTools es un único ejecutable Win32 en C++20, enlazado estáticamente. No tiene servicio ni base de datos. El instalador solo copia el ejecutable y crea los accesos.

- **Proceso residente.** `main.cpp` crea una ventana oculta, el icono de la bandeja y dos hooks globales de bajo nivel (ratón y teclado). Solo hay una instancia: abrir el programa otra vez muestra los ajustes de la que ya está en marcha.
- **Interfaz.** La rueda es una ventana con transparencia por píxel que se dibuja con GDI+ sobre una captura de lo que tiene debajo. Las demás ventanas (editor, censura, información, envío, ajustes) son independientes.
- **Acciones.** `actions.cpp` decide qué opciones ofrece cada tipo de archivo y las ejecuta. Las conversiones van en un hilo de trabajo; las que abren diálogos o usan el portapapeles, en el de la interfaz.
- **Procesos externos.** ffmpeg, ExifTool y el `tar.exe` de Windows se ejecutan ocultos dentro de un *job object*, así que terminan si se cancela la tarea o se cierra FileTools.

El recorrido de una conversión es:

1. El hook del ratón detecta un arrastre y el del teclado, la tecla.
2. Una ventana invisible bajo el cursor comprueba que se arrastran archivos. Si es texto, un enlace u otra cosa, no se muestra nada.
3. Aparece la rueda con las opciones de `ActionsFor`. Al soltar, `RunAction` hace el trabajo.
4. El resultado se escribe con un nombre provisional (`nombre.filetools-tmp.ext`) y se renombra al terminar. Si se cancela o falla, se borra.
5. La rueda muestra el resultado. Si ya está cerrada, avisa una notificación.

### Dependencias

| Biblioteca | Uso | Si falta al compilar |
|---|---|---|
| qpdf | Editar PDF y leer su texto | No compila |
| libwebp | Leer y escribir WEBP | WEBP desaparece de la rueda |
| libavif (con aom) | Leer y escribir AVIF | AVIF desaparece de la rueda |
| lunasvg | Dibujar SVG | Se usa Direct2D, que no admite `<pattern>`, `<mask>`, `<marker>` ni `<style>` |

Lo demás lo aporta Windows: WIC (imágenes), Windows.Data.Pdf (dibujar PDF), Windows.Media.Ocr (OCR), Windows ML (quitar fondo), WinHTTP (aviso de versión) y Winsock (envío).

## Estructura del proyecto

| Ruta | Contenido |
|---|---|
| [src/main.cpp](src/main.cpp) | Bandeja, hooks globales, atajos y línea de comandos |
| [src/wheel.cpp](src/wheel.cpp) | Rueda: ventana, cristal, destino del arrastre y resultado |
| [src/actions.cpp](src/actions.cpp) | Catálogo de acciones por tipo de archivo y su ejecución |
| [src/common.cpp](src/common.cpp) | Utilidades, archivos provisionales, procesos externos y ajustes en el Registro |
| [src/i18n.cpp](src/i18n.cpp) | Textos en inglés; la clave es el texto en español |
| [src/image.cpp](src/image.cpp) | Imágenes con WIC, libwebp y libavif |
| [src/editor.cpp](src/editor.cpp) | Editor de imágenes |
| [src/bgremove.cpp](src/bgremove.cpp) | Quitar fondo: U²-Net con Windows ML y refinado del borde |
| [src/vectorize.cpp](src/vectorize.cpp) | Vectorizar imágenes a SVG |
| [src/svg.cpp](src/svg.cpp) | Dibujar SVG con lunasvg (Direct2D como respaldo) |
| [src/svgtext.cpp](src/svgtext.cpp) | Texto de los SVG con DirectWrite cuando se usa Direct2D |
| [src/pdf.cpp](src/pdf.cpp) | Dibujar PDF y escritor de PDF |
| [src/pdfedit.cpp](src/pdfedit.cpp) | Unir, dividir, rotar, limpiar y comprimir PDF con qpdf |
| [src/pdftext.cpp](src/pdftext.cpp) | Extraer el texto incrustado de un PDF |
| [src/ocr.cpp](src/ocr.cpp) | OCR y detección de datos sensibles |
| [src/redact.cpp](src/redact.cpp) | Ventana para revisar la censura |
| [src/docs.cpp](src/docs.cpp) | DOCX, Markdown, HTML, TXT y PDF de texto |
| [src/zip.cpp](src/zip.cpp) | Lector y escritor de ZIP para los documentos de Office |
| [src/media.cpp](src/media.cpp) | ffmpeg y `tar.exe` |
| [src/fileinfo.cpp](src/fileinfo.cpp) | Hashes, metadatos y limpieza de documentos de Office |
| [src/infopanel.cpp](src/infopanel.cpp) | Ventana de hash y metadatos |
| [src/fileserver.cpp](src/fileserver.cpp) | Servidor HTTP para descargar desde la red local |
| [src/sendpanel.cpp](src/sendpanel.cpp) | Ventana de enviar |
| [src/qrcode.cpp](src/qrcode.cpp) | Generador de códigos QR |
| [src/capture.cpp](src/capture.cpp) | Capturas de pantalla |
| [src/launcher.cpp](src/launcher.cpp) | Programas de la Lanzadera |
| [src/settingspanel.cpp](src/settingspanel.cpp) | Ventana de ajustes |
| [src/history.cpp](src/history.cpp) | Resultados recientes |
| [src/update.cpp](src/update.cpp) | Aviso de versión nueva |
| [src/floatshelf.cpp](src/floatshelf.cpp) | Tarjetas flotantes |
| [src/shellutil.cpp](src/shellutil.cpp) | Miniaturas, portapapeles, Explorador, compartir y detección de juegos |
| [src/gfx.cpp](src/gfx.cpp), [src/glass.cpp](src/glass.cpp) | Dibujo y estilo de cristal compartidos |
| [res/](res/) | Icono, manifiesto, versión del ejecutable, fuente de iconos y modelo `u2netp.onnx` |
| [tests/](tests/) | Pruebas de extremo a extremo y comprobación de traducciones |
| [packaging/](packaging/) | Instalador, archivos de la release y manifiestos de winget |
| [.github/workflows/build.yml](.github/workflows/build.yml) | Compilación, pruebas y publicación |
| `assets/`, `docs/` | Imágenes de la documentación |

## Cómo funciona cada parte

### Rueda

- Una tecla pulsada demasiado pronto se reintenta durante 400 ms, porque algunas aplicaciones tardan en iniciar el arrastre.
- El resultado queda en la rueda 90 segundos; un mensaje sin archivos, 4,5 y un error, 7.
- El porcentaje aparece con los pasos de la tarea y con el avance de ffmpeg.
- El menú de la bandeja recuerda los 10 últimos resultados que siguen existiendo.

### Imágenes

- **Convertir** usa la calidad de los ajustes. Al 100 %, WEBP y AVIF se guardan sin pérdida y JPG y HEIC a calidad máxima, el JPG sin submuestreo de color.
- **Comprimir** reduce el lado largo a 2560 px como máximo y guarda con calidad 72; los PNG pasan a una paleta de 256 colores. BMP, TIFF y GIF se guardan como JPG, o como PNG si tienen transparencia.
- **Fondo** pone la imagen sobre un degradado, con esquinas redondeadas y sombra.
- **SVG de entrada:** se dibuja a 2048 px por el lado largo, o hasta 8192 si el SVG es mayor. Las fuentes habituales de Linux (Liberation, DejaVu) se sustituyen por sus equivalentes de Windows.
- **Vectorizar** reduce la imagen a 1600 px y a una paleta de hasta 16 colores, traza el contorno de cada zona y lo convierte en líneas y curvas. Conserva la transparencia.

### Editor de imágenes

| Pestaña | Contenido |
|---|---|
| **Ajustes** | Brillo, contraste, saturación, temperatura, nitidez, rotar y voltear |
| **Anotar** | Lápiz, resaltador, flecha, rectángulo, elipse y texto, con color y grosor |
| **Recortar** | Libre, original, 1:1, 4:3, 16:9 o 9:16, y detección automática de bordes |
| **Fondo** | Quitar el fondo con **Umbral** y **Borde suave** |
| **Tamaño** | Tiradores, deslizador del 10 al 400 % y porcentajes fijos (25, 50, 75, 150, 200 y 400 %) |

- En **Tamaño**, las esquinas mantienen la proporción y los lados cambian solo el ancho o el alto. Una línea discontinua marca el tamaño original. Con un recorte activo se escala la zona recortada. El máximo es de 16384 px de lado.
- Las pestañas se combinan entre sí. La copia se guarda a resolución completa como `nombre editado.ext`, `nombre escalado.ext` si solo se escala o `nombre sin fondo.png` si se quita el fondo.
- Atajos: **Ctrl+Z** deshace, **Ctrl+S** o **Intro** guarda y **Esc** cierra.

### Quitar el fondo

El modelo `u2netp`, la versión ligera de [U²-Net](https://github.com/xuebinqin/U-2-Net), va incrustado en el ejecutable y se ejecuta en local. Trabaja a 320 × 320 px; después el borde se refina con la imagen a mayor resolución para conservar detalles como el pelo. En una foto de 2400 × 1600 px tarda alrededor de un segundo.

- **Umbral** decide cuánto de lo dudoso se quita: súbelo para quitar más fondo y bájalo para conservar más del sujeto.
- **Borde suave** va de un corte nítido a un contorno difuminado.

Los dos van de 0 a 100, empiezan en 50 y se recuerdan.

### PDF

| Operación | Cómo se hace |
|---|---|
| Unir, dividir, rotar y limpiar | qpdf copia las páginas sin convertirlas en imagen |
| Comprimir | Reduce las imágenes a 1600 px y calidad 65 si así ocupan menos, y compacta el archivo. El texto no cambia |
| Convertir a JPG o PNG | Todas las páginas a 300 ppp. Si hay varias, en una carpeta |
| Extraer texto y convertir a DOCX, TXT o MD | Usa el texto del PDF. El OCR solo lee las páginas sin texto o cuyas fuentes no permiten extraerlo |
| Censurar | Convierte las páginas en imagen a 200 ppp |

Al unir, los archivos se ordenan por nombre como en el Explorador.

### Censura

Se marcan correos, teléfonos y series largas de dígitos, IBAN, DNI y NIE, números de cuatro o más cifras y direcciones web. En la ventana, **Ctrl+Z** deshace, **RePág** y **AvPág** cambian de página, **Ctrl+S** o **Intro** guarda y **Esc** cierra. Las zonas se ven algo transparentes para poder comprobarlas; en la copia son negras del todo.

### Hash e Info

- **Hash** calcula MD5, SHA-1, SHA-256 y SHA-512. En una carpeta, de todos los archivos que contiene, hasta 2000. Al pegar un hash en la caja de arriba se comprueba si coincide.
- **Info** muestra los datos del archivo (tamaño, fechas, atributos y de dónde se descargó), las propiedades de Windows y, con ExifTool, todas sus etiquetas: EXIF, GPS, XMP, IPTC, QuickTime, ID3, PDF y otras. Admite hasta 20 archivos a la vez. Se puede buscar, y **Quitar metadatos** crea una copia limpia.
- Doble clic en una fila copia su valor, **Copiar** copia las filas seleccionadas y **Copiar todo**, la tabla.

### Limpiar metadatos

**Limpiar** guarda `nombre sin metadatos.ext`:

| Tipo | Cómo |
|---|---|
| JPG y PNG | Sin recomprimir; conserva el perfil de color. Un JPG con orientación pasa por el método de la fila siguiente |
| Otras imágenes | Con ExifTool si está instalado; si no, se recodifican |
| Audio y vídeo | ffmpeg copia las pistas sin recodificar y descarta etiquetas, capítulos y GPS. Sin ffmpeg se usa ExifTool |
| Office y OpenDocument (DOCX, XLSX, PPTX, ODT…) | Se vacían las propiedades: autor, empresa, fechas, plantilla y otras |
| PDF | Las páginas se copian a un documento nuevo, sin propiedades, XMP ni versiones anteriores |
| Resto | ExifTool, para los formatos que sabe escribir |

La copia tampoco conserva el origen de descarga que Windows guarda junto a los archivos bajados de Internet.

### Audio y vídeo

Todo pasa por ffmpeg. **Comprimir** genera un MP4 (H.264, CRF 28, 1920 px de ancho como máximo) o un MP3 a 128 kb/s, y descarta el resultado si ocupa más que el original. **Normalizar** ajusta el volumen a −16 LUFS.

`ffmpeg.exe` se busca, por este orden, en la carpeta de FileTools y su subcarpeta `bin`, en el PATH, en los enlaces de winget, en `Archivos de programa\ffmpeg\bin` y en `C:\ffmpeg\bin`. ExifTool se busca primero en la ruta elegida en los ajustes y después en los mismos sitios y en sus carpetas de instalación habituales. Se comprueba en cada uso, así que no hace falta reiniciar tras instalarlos.

### Archivos comprimidos

Se usa el `tar.exe` de Windows (10 1803 o superior), que también abre 7Z, RAR, GZ, BZ2 y XZ. Si no admite un nombre, por ejemplo en otro alfabeto, el mensaje lo indica.

### Lanzadera y capturas

- Ctrl+Mayús solo cuenta si se sueltan en menos de medio segundo y sin otra tecla, botón ni rueda del ratón de por medio. Los atajos como Ctrl+Mayús+T siguen funcionando. Durante un arrastre no se abre.
- La captura congela todos los monitores. Las flechas mueven la selección 1 px, o 10 con Mayús; con Ctrl mueven el borde derecho o el inferior. Encima se ven las dimensiones en píxeles.
- El archivo se llama `Captura AAAA-MM-DD HH.MM.SS.png` y va a la carpeta de capturas de Windows, o a Descargas o al Escritorio si así está en los ajustes.
- Admite archivos `.exe` y accesos directos. El diálogo se abre en la carpeta de programas del menú Inicio.
- La detección de juegos combina el aviso de pantalla completa de Windows, el tamaño de la ventana, el ratón retenido y la lista de juegos que guarda Windows.

### Menú de la bandeja

El clic derecho en el icono abre un menú con los ajustes, la ayuda, los resultados recientes, dónde guardar, la calidad, iniciar con Windows, cerrar las tarjetas flotantes, las licencias y salir. Con tareas en marcha también permite cancelarlas.

### Aviso de versión nueva

Es la única conexión a Internet que FileTools hace por su cuenta. Como mucho una vez al día pide a la API de GitHub la última release y compara su número. No descarga ni instala nada ni envía datos de los archivos, y avisa una sola vez de cada versión.

## Configuración

Los ajustes se guardan en el Registro, en `HKEY_CURRENT_USER\Software\FileTools`. Para volver a los valores por defecto, cierra FileTools y borra esa clave.

| Valor | Tipo | Por defecto | Contenido |
|---|---|---|---|
| `OutputMode` | DWORD | 0 | 0 junto al original, 1 Descargas, 2 Escritorio |
| `Quality` | DWORD | 100 | Calidad al convertir, de 30 a 100 |
| `StartWithWindows` | DWORD | 0 | Iniciar con Windows |
| `Notifications` | DWORD | 1 | Avisar al terminar una tarea en segundo plano |
| `CheckUpdates` | DWORD | 1 | Avisar de versiones nuevas |
| `Language` | DWORD | 0 | 0 el de Windows, 1 español, 2 inglés |
| `WheelHotkey` | DWORD | Ctrl+Alt+Espacio | Modificadores en la parte alta y tecla virtual en la baja |
| `SettingsHotkey` | DWORD | Ctrl+Alt+S | Igual que el anterior |
| `LauncherHotkey` | DWORD | Ctrl+Mayús | Igual; sin tecla significa pulsar y soltar |
| `Welcomed` | DWORD | 0 | 1 cuando ya se mostró el mensaje de bienvenida |
| `Presets` | Texto | `webp:80:1920:0`, `jpg:85:1280:0` y `avif:60:0:0` | `formato:calidad:lado máximo:activado`, separados por `\|`. Lado 0 conserva el tamaño |
| `LauncherApps` | Texto | Vacío | Rutas de los programas de la Lanzadera, separadas por `\|` |
| `RecentResults` | Texto | Vacío | Rutas de los últimos resultados, separadas por `\|` |
| `ExifToolPath` | Texto | Vacío | Ruta de `exiftool.exe` elegida a mano |
| `CutoutThreshold`, `CutoutSoftness` | Texto | 50 | Umbral y borde suave al quitar el fondo |
| `UpdateCheckedAt`, `UpdateAnnounced` | Texto | Vacío | Última consulta y última versión anunciada |

Iniciar con Windows añade además el valor `FileTools` en `HKEY_CURRENT_USER\Software\Microsoft\Windows\CurrentVersion\Run`.

Un atajo nuevo debe llevar Ctrl o Alt. Si otra aplicación ya lo usa, se mantiene el anterior. **Restablecer** vuelve al de por defecto.

El instalador trabaja en `%LOCALAPPDATA%\Programs\FileTools`, sin permisos de administrador. Antes de copiar cierra FileTools si está abierto y, si «Iniciar con Windows» estaba activado, lo hace apuntar a la copia instalada. Al desinstalar se quita ese valor, pero los ajustes se conservan.

## Línea de comandos

```text
FileTools.exe --run <acción> [opciones] <archivos…>
```

| Acción | Qué hace |
|---|---|
| `to:<ext>` | Convierte a ese formato. TAR.GZ es `to:tgz` |
| `preset:<formato>:<calidad>:<lado máximo>` | Convierte como un preajuste, por ejemplo `preset:webp:80:1920` |
| `act:zip` | Comprime los archivos en un ZIP |
| `tool:compress`, `tool:metadata`, `tool:rotate` | Comprimir, limpiar metadatos y rotar |
| `tool:info`, `tool:hash` | Metadatos y hash |
| `tool:nobg`, `tool:background`, `tool:crop` | Quitar el fondo, añadir un fondo y recortar los bordes de una imagen |
| `tool:redact`, `tool:ocr` | Censurar **sin revisión** y extraer texto |
| `tool:split`, `tool:merge` | Dividir un PDF; unir PDF, imágenes o documentos |
| `tool:count` | Contar palabras de un documento o medir una carpeta |
| `tool:mute`, `tool:audio`, `tool:gif`, `tool:frame` | Herramientas de vídeo |
| `tool:normalize`, `tool:mono`, `tool:silence` | Herramientas de audio |
| `tool:extract` | Extraer un archivo comprimido |

| Opción | Qué hace |
|---|---|
| `--log <archivo>` | Escribe el resultado en un archivo UTF-8 |
| `--defaults` | Ignora los ajustes guardados |
| `--lang es\|en` | Idioma de los mensajes y de los nombres de archivo |
| `--cancel-after <ms>` | Cancela la tarea pasado ese tiempo; lo usan las pruebas |

El código de salida es 0 si todo fue bien y 1 si falló. La primera línea del log es `OK` o `ERROR`, un tabulador y el mensaje. Después va un archivo generado por línea; `tool:info` y `tool:hash` escriben en su lugar grupo, nombre y valor separados por tabuladores.

FileTools no es un programa de consola, así que PowerShell no espera a que termine. Para esperar y leer el código de salida:

```powershell
& .\FileTools.exe --run to:webp foto.jpg | Out-Null
$LASTEXITCODE
```

Otras órdenes abren una ventana sin pasar por la rueda:

| Orden | Ventana |
|---|---|
| `--settings` | Ajustes |
| `--send <archivos…>` | Enviar a otro dispositivo |
| `--redact <archivo>` | Censurar con revisión |
| `--edit <0\|1\|2> <archivo>` | Editor en Ajustes, Anotar o Recortar |
| `--panel tool:info <archivos…>` | Información; con `tool:hash`, hashes |
| `--preview <0\|1\|2> <opción> <salida.png> <archivo> [resultado]` | Dibuja la rueda en un PNG, para depurar |

## Servidor de envío

Mientras la ventana **Enviar** está abierta, FileTools sirve los archivos por HTTP en la red local, en una dirección como `http://192.168.1.34:8765/k3j9xq2a/`.

- **Puerto:** 8765 o el primero libre entre 8766–8769 y 8780–8782. Si no hay ninguno, el que asigne Windows.
- **Clave:** ocho caracteres aleatorios nuevos cada vez. Sin ella el servidor responde 404.
- **Rutas:** `/<clave>/` es la página con la lista, y `/<clave>/<n>/<nombre>` descarga el archivo número `n`, desde 0. Con `?view` se muestra en vez de descargarse; lo usa la vista previa de JPG, PNG, GIF y WEBP.
- **HTTP:** acepta GET y HEAD, y peticiones de rango para reanudar descargas. Atiende hasta 32 conexiones a la vez.
- **Seguridad:** el tráfico no va cifrado. Úsalo en redes de confianza.

La ventana indica cuándo se conecta un dispositivo y el progreso de cada descarga. La primera vez, Windows puede preguntar si permite el acceso a la red: acepta en **redes privadas**. **Bluetooth…** abre el asistente de Windows con los archivos elegidos y **Compartir…**, el panel Compartir, con Uso compartido cercano.

## Compilación

```powershell
.\build.ps1
```

| Parámetro | Por defecto | Qué hace |
|---|---|---|
| `-Config` | `Release` | Configuración de compilación; también `Debug` |
| `-Arch` | `x64` | Procesador: `x64`, `x86` o `arm64` |
| `-Test` | No | Ejecuta las pruebas al terminar |
| `-BuildDir` | `build`, o `out\build-<arch>` si no es x64 | Carpeta de compilación |

El script usa el Visual Studio más reciente. Busca CMake en el PATH, en `out\tools` y en Visual Studio, por ese orden, y usa el vcpkg de `VCPKG_ROOT` si está definido o el de Visual Studio si no. Las dependencias de [vcpkg.json](vcpkg.json) se compilan la primera vez, lo que puede tardar varios minutos, y se enlazan estáticamente.

A mano, con `VCPKG_ROOT` definido:

```powershell
cmake -S . -B build -A x64 -DCMAKE_TOOLCHAIN_FILE="$env:VCPKG_ROOT\scripts\buildsystems\vcpkg.cmake"
cmake --build build --config Release
```

## Pruebas

```powershell
python tests\check_i18n.py
python tests\run_tests.py build\Release\FileTools.exe
```

- `check_i18n.py` comprueba que todos los textos de la interfaz tienen traducción.
- `run_tests.py` crea archivos de ejemplo en una carpeta temporal, ejecuta FileTools con `--run --defaults` y revisa lo que escribe. `-k <texto>` elige pruebas por nombre y `-j <n>` cuántas van a la vez.

Solo necesitan Python 3.9 o superior, sin paquetes. Las que usan ffmpeg u OCR se omiten si no están disponibles; `--require ffmpeg ocr` las exige.

`packaging\test-package.ps1` prueba el portable y la instalación, actualización y desinstalación. Cambia los ajustes y la instalación del equipo, así que solo funciona en GitHub Actions.

Para añadir un texto a la interfaz, escríbelo en español dentro de `T(L"…")` y añade su traducción en [src/i18n.cpp](src/i18n.cpp).

## Publicar una versión

1. Cambia el número de versión en `CMakeLists.txt`, `vcpkg.json`, `res/FileTools.rc`, `res/FileTools.manifest` y la insignia de los dos README.
2. En `CHANGELOG.md`, añade una sección con el número y la fecha, por ejemplo `## 1.4.0 - 2026-12-31`. Será el texto de la release.
3. Pasa las pruebas con `.\build.ps1 -Test` y sube los cambios a `main`.
4. Cuando GitHub Actions termine bien, crea y sube una etiqueta con el mismo número y una «v» delante, por ejemplo `v1.4.0`.
5. Revisa el borrador de la release y publícalo.

[GitHub Actions](.github/workflows/build.yml) compila y prueba cada push a `main` y cada pull request, en x64, x86 y ARM64. Con una etiqueta comprueba además que coincide con `CMakeLists.txt`, crea la release en borrador con los instaladores, los portables y `SHA256SUMS`, y genera los manifiestos de winget con [packaging/winget.ps1](packaging/winget.ps1). Enviarlos a `winget-pkgs` es un paso manual.

Para generar los mismos archivos en local, compila y ejecuta `.\packaging\package.ps1 -Arch x64`; quedan en `out\release`. Usa [Inno Setup](https://jrsoftware.org/isinfo.php) y, si no está en el PATH, descarga una copia en `out\tools`.

El programa y el instalador se firman si el repositorio tiene los secretos `SIGNING_CERTIFICATE_BASE64` y `SIGNING_CERTIFICATE_PASSWORD`.

## Iconos y recursos

Los iconos de la interfaz son [Fluent UI System Icons](https://github.com/microsoft/fluentui-system-icons). Van en el ejecutable como una fuente reducida, `res/icons.ttf`, y no dependen de las fuentes instaladas. Para cambiar o añadir uno, edita la tabla de [res/make-icon-font.py](res/make-icon-font.py), descarga la fuente y el JSON de [su repositorio](https://github.com/microsoft/fluentui-system-icons/tree/main/fonts) y regenera la fuente:

```powershell
pip install fonttools
python res\make-icon-font.py FluentSystemIcons-Regular.ttf FluentSystemIcons-Regular.json
```

El icono de la aplicación, `res/FileTools.ico`, y el logo de los README, `docs/icon.png`, se regeneran con Windows PowerShell 5.1:

```powershell
powershell -File res\make-icon.ps1
```
