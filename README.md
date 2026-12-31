<p align="center">
	<a href="README.md"><img src="https://img.shields.io/badge/Espa%C3%B1ol-238636?style=for-the-badge" alt="Español (idioma actual)" /></a>
	<a href="README.en.md"><img src="https://img.shields.io/badge/English-30363D?style=for-the-badge" alt="Read in English" /></a>
</p>

<p align="center">
	<img src="docs/icon.png" alt="Logo de FileTools" width="140" />
</p>

<h1 align="center">FileTools</h1>

<p align="center">
	<a href="https://github.com/FranciscoFdez05/FileTools/releases/latest"><img src="https://img.shields.io/badge/versi%C3%B3n-1.4.0-3DDC97" alt="Versión 1.4.0" /></a>
	<a href="https://github.com/FranciscoFdez05/FileTools/actions/workflows/build.yml"><img src="https://img.shields.io/github/actions/workflow/status/FranciscoFdez05/FileTools/build.yml?branch=main&label=CI&logo=github" alt="Estado de la compilación y las pruebas" /></a>
	<a href="LICENSE"><img src="https://img.shields.io/badge/licencia-MIT-blue" alt="Licencia MIT" /></a>
</p>

<p align="center">
	<img src="https://img.shields.io/badge/Windows-10%20%7C%2011-0078D4" alt="Compatible con Windows 10 y 11" />
	<img src="https://img.shields.io/badge/arquitectura-x64%20%7C%20x86%20%7C%20ARM64-6E7681" alt="Arquitecturas x64, x86 y ARM64" />
	<img src="https://img.shields.io/badge/C%2B%2B-20-00599C" alt="Escrito en C++20" />
</p>

FileTools convierte, edita y gestiona archivos arrastrándolos a una rueda de cristal que aparece junto al cursor. Es una aplicación nativa de Windows para quien trabaja a diario con imágenes, PDF, documentos, audio o vídeo y no quiere abrir un programa distinto para cada tarea. Todo se procesa en el propio equipo, en un único `.exe`, con interfaz en español e inglés.

> [!NOTE]
> FileTools es un proyecto independiente. No es un producto oficial de Microsoft ni está respaldado por esa empresa.

<p align="center">
	<img src="assets/preview.png" alt="Rueda de conversión de FileTools abierta sobre el editor de imágenes" width="840" />
</p>

## ✨ Características ✨

| Tipo | Convertir a | Herramientas |
|---|---|---|
| **Imágenes** (JPG, PNG, WEBP, HEIC, TIFF, AVIF, BMP, GIF, ICO, SVG) | JPG, PNG, WEBP, HEIC, TIFF, AVIF, BMP, SVG (vectorizar), PDF, DOCX | Comprimir, limpiar metadatos, editar, anotar, fondo, quitar fondo, recortar, escalar, censurar, rotar, extraer texto (OCR) |
| **PDF** | DOCX, JPG, PNG, TXT, MD | Comprimir, dividir, unir (PDF e imágenes), rotar, censurar, extraer texto, limpiar metadatos |
| **Documentos** (TXT, MD, HTML, DOCX y cualquier archivo de texto) | DOCX, TXT, MD, HTML, PDF | Unir, contar palabras, hash, limpiar metadatos |
| **Audio** | MP3, M4A, WAV, FLAC, OGG, OPUS, AIFF, WMA | Comprimir, normalizar, mono, quitar silencios, limpiar metadatos |
| **Vídeo** | MP4, MOV, MKV, WEBM, AVI, WMV, GIF, MP3 | Comprimir, silenciar, extraer audio, GIF, rotar, fotograma, limpiar metadatos |
| **Archivos comprimidos** (ZIP, TAR, TAR.GZ, 7Z, RAR) y carpetas | ZIP, TAR, TAR.GZ | Extraer, hash, tamaño de carpeta |
| **Cualquier otro archivo** | ZIP, TAR, TAR.GZ | Hash, limpiar metadatos |

- **Acciones** para cualquier archivo o carpeta: copiar, copiar la ruta, mover, ZIP, abrir una terminal, flotar, compartir, abrir con, info y hash. **Flotar** deja una tarjeta en pantalla para arrastrar los archivos más tarde.
- **PDF sin perder calidad:** unir, dividir, rotar y limpiar copian las páginas tal cual, y el texto sigue siendo texto.
- **Censurar con revisión:** el OCR marca correos, teléfonos, números, IBAN y enlaces; tú quitas o añades zonas antes de guardar la copia.
- **Enviar a otro dispositivo** de la misma red con un enlace o un código QR, o por Bluetooth y Uso compartido cercano.
- **Editor de imágenes** con ajustes, anotaciones, recorte, cambio de tamaño y eliminación del fondo.
- **Lanzadera** (Ctrl+Mayús): capturas de pantalla y hasta siete programas propios, sin necesidad de archivos.
- **Hash y metadatos** en una ventana donde comprobar un hash, buscar etiquetas y crear una copia limpia.
- **Progreso en la rueda:** porcentaje, cancelación con un clic y los 10 últimos resultados en el menú de la bandeja.
- **Línea de comandos** para ejecutar las mismas conversiones sin interfaz.

## 🖥 Requisitos

**Para usarlo:** Windows 10 (1809) o Windows 11, en procesadores x64, x86 o ARM64. Lo demás es opcional; si falta un componente, FileTools indica qué instalar.

| Para | Necesitas |
|---|---|
| Audio y vídeo | [ffmpeg](https://ffmpeg.org): `winget install Gyan.FFmpeg`, o `ffmpeg.exe` junto a `FileTools.exe` |
| HEIC | «Extensiones de imagen HEIF» y «Extensiones de vídeo HEVC» de Microsoft Store |
| Quitar fondo | Windows 10 2004 o superior |
| OCR (extraer texto, censurar, PDF escaneados) | Un idioma de Windows con reconocimiento óptico de caracteres; suele venir con el de la interfaz |
| Todos los metadatos y limpiar más formatos | [ExifTool](https://exiftool.org): `winget install OliverBetz.ExifTool`, o `exiftool.exe` junto a `FileTools.exe` |

**Para compilarlo:**

- Visual Studio 2022 o 2026 con la carga de trabajo **Desarrollo para el escritorio con C++**, que incluye el SDK de Windows y vcpkg.
- CMake 3.21 o superior. Suele venir con esa carga de trabajo; si no, `winget install Kitware.CMake`.
- Python 3.9 o superior, solo para las pruebas.

## 📦 Guía de instalación ⚙

Entra en la [última versión](https://github.com/FranciscoFdez05/FileTools/releases/latest) y descarga el archivo de tu procesador. Casi todos los PC son x64.

| Procesador | Instalador | Portable |
|---|---|---|
| Intel o AMD de 64 bits | `x64-setup` | `x64-portable` |
| ARM de 64 bits (Snapdragon) | `arm64-setup` | `arm64-portable` |
| Windows de 32 bits | `x86-setup` | `x86-portable` |

- **Instalador:** no pide permisos de administrador y crea el acceso en el menú Inicio. Para actualizar, ejecuta el de la versión nueva; los ajustes se conservan.
- **Portable:** un único `.exe` que funciona sin instalar nada. Guárdalo en una carpeta fija y ábrelo.

FileTools se queda en la bandeja del sistema, junto al reloj. Los archivos no llevan firma digital y Windows SmartScreen puede mostrar una advertencia; `SHA256SUMS`, en la misma página, permite comprobar que son los originales.

### Compilar desde el código

```powershell
git clone https://github.com/FranciscoFdez05/FileTools.git
cd FileTools
.\build.ps1
```

El script localiza Visual Studio, CMake y vcpkg, descarga y compila las dependencias y deja el programa en `build\Release\FileTools.exe`. Las demás opciones están en la [documentación](DOCUMENTACION.md#compilación).

## 📋 Guía de uso 🕹

### Primeros pasos

1. Empieza a arrastrar uno o varios archivos y, **sin soltar**, pulsa una tecla:

   | Tecla | Rueda |
   |---|---|
   | **Mayús** | Convertir a otro formato |
   | **Ctrl** | Herramientas |
   | **Alt** | Acciones |

2. Suelta los archivos sobre una opción. Puedes pulsar otra tecla durante el arrastre para cambiar de rueda.
3. El resultado aparece en el centro: **arrástralo** a donde quieras, haz **clic** para verlo en el Explorador o suéltalo sobre otra opción para encadenar operaciones.

Las conversiones y las herramientas guardan siempre una copia, por ejemplo `foto comprimido.jpg`, y no modifican el original. Para cancelar una tarea en curso, haz clic en el centro de la rueda o usa el menú de la bandeja.

### Atajos

| Atajo | Qué hace |
|---|---|
| **Ctrl+Alt+Espacio** | Abre la rueda con los archivos seleccionados en el Explorador. Se maneja con flechas, Intro, Tab y Esc |
| **Ctrl+Mayús**, pulsar y soltar | Abre la Lanzadera |
| **Ctrl+Alt+S** | Abre los ajustes |

La Lanzadera y Ctrl+Alt+Espacio no hacen nada con un juego, vídeo o presentación a pantalla completa en primer plano, ni con un juego en ventana. Si Windows usa Ctrl+Mayús para cambiar la distribución del teclado, ocurrirán las dos cosas.

### Capturas de pantalla

En la Lanzadera, **Región** permite arrastrar una zona o elegir una ventana con un clic; **Ventana** y **Pantalla** empiezan con esa selección hecha. Antes de confirmar puedes ajustarla con los tiradores, moverla o usar las flechas. Después:

| Acción | Atajo |
|---|---|
| Copiar al portapapeles | **Ctrl+C** |
| Guardar como PNG en la carpeta de capturas de Windows | **Ctrl+S** |
| Guardar y abrir en el editor | **Ctrl+E** |
| Copiar y guardar a la vez | **Intro** o doble clic |
| Cancelar | **Esc** o clic derecho |

**Añadir** pone un programa en la Lanzadera. Con clic derecho sobre él puedes quitarlo o abrir su ubicación.

### Censurar

<p align="center">
	<img src="assets/redact.png" alt="Ventana Censurar con los datos sensibles de una factura de ejemplo ya marcados" width="640" />
</p>

Arrastra para tapar otra zona y haz clic en una para quitarla. En un PDF, las páginas de la copia se convierten en imagen a propósito, para que no quede texto debajo de las zonas negras. El OCR puede no encontrarlo todo: revisa el resultado antes de compartirlo.

### Enviar a otro dispositivo

Elige **Enviar** en la rueda de herramientas y escanea el código QR con la cámara del móvil, o abre el enlace en un navegador de un dispositivo **conectado a la misma red**. El enlace lleva una clave aleatoria y deja de funcionar al pulsar **Detener** o cerrar la ventana. Las carpetas se envían como ZIP.

### Ajustes

<p align="center">
	<img src="assets/settings.png" alt="Ventana de ajustes de FileTools" width="640" />
</p>

Se abren con **Ctrl+Alt+S**, con un clic en el icono de la bandeja o al volver a abrir `FileTools.exe`. Los cambios se guardan al momento.

| Ajuste | Por defecto | Opciones |
|---|---|---|
| Guardar resultados en | Junto al original | Junto al original, Descargas o Escritorio |
| Calidad al convertir (JPG, WEBP, AVIF, HEIC) | 100 % | 60, 75, 85, 90, 95 o 100 %. Al 100 %, WEBP y AVIF se guardan sin pérdida |
| Iniciar con Windows | Desactivado | Activado o desactivado |
| Avisar cuando termine una tarea en segundo plano | Activado | Los errores se avisan siempre |
| Avisar cuando haya una versión nueva | Activado | Consulta GitHub como mucho una vez al día; no descarga ni instala nada |
| ExifTool | Se busca solo | **Elegir…** indica dónde está `exiftool.exe` |
| Preajustes de imagen | Tres, desactivados | Formato, calidad y tamaño máximo. Los activados aparecen en la rueda de convertir |
| Atajos de teclado | Los de la tabla anterior | Cualquier combinación con Ctrl o Alt |
| Idioma | Automático (el de Windows) | Automático, español o inglés |

**Comprimir** usa siempre su propia calidad, pensada para reducir tamaño.

### Línea de comandos

```powershell
FileTools.exe --run to:webp foto.jpg
FileTools.exe --run preset:webp:80:1920 foto.jpg
FileTools.exe --run tool:compress --log resultado.txt captura.png
FileTools.exe --run tool:hash --log hashes.txt video.mp4
```

Todas las acciones y opciones están en la [documentación](DOCUMENTACION.md#línea-de-comandos).

### Limitaciones

- Al pasar un PDF a DOCX, TXT o MD se conserva el texto, no la maquetación (columnas, tablas, imágenes).
- El texto de un PDF censurado deja de ser seleccionable. Modificar un PDF firmado invalida su firma digital.
- Comprimir falla con un aviso si el resultado no ocupa menos que el original.
- Vectorizar a SVG funciona mejor con logos, iconos y dibujos; las fotos quedan con aspecto de póster.
- Quitar el fondo funciona mejor con un sujeto claro; en escenas muy cargadas puede dejar restos.
- El efecto de cristal se calcula al abrir la rueda; si el fondo cambia mientras está abierta, no se actualiza.

### Problemas frecuentes

| Problema | Solución |
|---|---|
| La rueda no aparece | Pulsa la tecla después de empezar a arrastrar. Solo sale con archivos, no con texto ni enlaces |
| El audio y el vídeo no funcionan | Instala ffmpeg. No hace falta reiniciar FileTools |
| El otro dispositivo no carga la página | Comprueba que ambos están en la misma red, que esta es **privada** en Windows y que el firewall permite FileTools. Si el PC tiene varias redes, usa **Cambiar de red** |
| «OCR no disponible» | Añade en Windows un idioma con reconocimiento óptico de caracteres |
| Un atajo no funciona | Otra aplicación lo usa. Cámbialo en los ajustes |

### Documentación

- [Documentación completa](DOCUMENTACION.md)
- [Historial de cambios](CHANGELOG.md)

## 🤝 Contribuciones 🤝

Las contribuciones son bienvenidas: abre un [issue](https://github.com/FranciscoFdez05/FileTools/issues) para proponer cambios o informar de errores, o envía un pull request.

Antes de enviarlo, comprueba que el proyecto compila y pasa las pruebas:

```powershell
.\build.ps1 -Test
```

Para publicar una versión se actualiza su número y el `CHANGELOG.md`, y se sube una etiqueta como `v1.4.0`; GitHub Actions compila, prueba y deja la release en borrador. Los pasos completos están en [Publicar una versión](DOCUMENTACION.md#publicar-una-versión).

## 📜 Licencia

FileTools se distribuye bajo la [licencia MIT](LICENSE). Incluye dos recursos de terceros:

- [Fluent UI System Icons](https://github.com/microsoft/fluentui-system-icons), de Microsoft, con [licencia MIT](res/ICONS-LICENSE.txt).
- El modelo `u2netp` de [U²-Net](https://github.com/xuebinqin/U-2-Net), con [licencia Apache 2.0](res/U2NET-LICENSE.txt).

**Licencias…**, en el menú de la bandeja, muestra también las de las bibliotecas que lleva dentro.

---

<p align="center">Developed with ❤ by <a href="https://github.com/FranciscoFdez05">Francisco</a></p>
