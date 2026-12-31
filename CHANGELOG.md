# Cambios

## 1.4.0 - 2026-12-31

### Cambiado

- **Los PDF ya no se convierten en imagen** al unir, dividir, rotar, comprimir o limpiar metadatos: conservan el texto
  seleccionable. Comprimir solo reduce las imágenes que llevan dentro. Extraer texto y convertir a DOCX, TXT o MD leen el texto del propio PDF; el OCR queda para
  las páginas escaneadas.
- Los archivos de descarga cambian de nombre. En lugar de `FileTools.exe` hay un instalador (`-setup.exe`) y un portable
  (`-portable.exe`) para cada tipo de procesador.
- La Lanzadera exige una pulsación más corta de Ctrl+Mayús: medio segundo en lugar de uno, y sin otras teclas, botones
  ni rueda del ratón de por medio.

### Añadido

- **Instalador** para Windows, sin permisos de administrador: acceso en el menú Inicio, icono de escritorio opcional y
  desinstalador. Las versiones siguientes se instalan encima y conservan los ajustes.
- **Versiones para ARM de 64 bits y para Windows de 32 bits**, además de la de x64.
- **Revisar antes de censurar.** Una ventana muestra las zonas detectadas y permite quitarlas o añadir otras antes de
  guardar la copia.
- **Cancelar y ver el progreso.** El centro de la rueda muestra el porcentaje, también con audio y vídeo, y un clic
  cancela la tarea. Al salir de FileTools se detienen también ffmpeg y los demás procesos que haya abierto.
- **Preajustes de imagen:** hasta tres combinaciones de formato, calidad y tamaño máximo que aparecen en la rueda de
  convertir. Se eligen en los ajustes.
- **Resultados recientes** en el menú de la bandeja, con los 10 últimos archivos creados.
- **Interfaz en inglés**, automática según el idioma de Windows o elegida en los ajustes.
- **Aviso de versión nueva.** Consulta GitHub como mucho una vez al día y no descarga nada. Se puede desactivar.
- **Licencias…** en el menú de la bandeja muestra las licencias de los componentes incluidos.

### Corregido

- Crear un TAR o TAR.GZ fallaba con archivos cuyo nombre empieza por `@` o `-`.
- Comprimir audio o vídeo podía dejar un archivo mayor que el original. Ahora avisa y no lo guarda.
- FileTools podía fallar al salir después de haber usado la rueda.
- Los ZIP guardan bien los nombres con caracteres como `€`. Si el `tar` de Windows no admite un nombre, por ejemplo en
  otro alfabeto, el mensaje lo dice.
- Una conversión interrumpida ya no deja un archivo a medias con el nombre definitivo.
- La rueda ya no llega a verse al arrastrar texto, enlaces u otra cosa que no sean archivos. También reconoce mejor el
  arrastre si la ventana de origen queda tapada o si la tecla se pulsa justo al empezar.
- La Lanzadera y Ctrl+Alt+Espacio ya no se abren sobre un juego en ventana. Antes solo se evitaba a pantalla completa.
- La Lanzadera no se abría con una ventana maximizada si la barra de tareas estaba oculta o en otro monitor.
- Mayús, Ctrl o Alt podían quedarse «pulsadas» tras bloquear el equipo o un aviso de UAC: la rueda no salía o la
  Lanzadera se abría con una sola tecla. AltGr ya no cuenta como Ctrl.

## 1.3.1

### Correcciones

- **La rueda se abría en juegos.** Mover el ratón con el botón pulsado y tocar Ctrl, Mayús o Alt abría la rueda
  aunque no se arrastrasen archivos. Ahora solo se abre durante un arrastre real de archivos, y la Lanzadera
  (Ctrl+Mayús) no se abre con un juego, vídeo o presentación a pantalla completa en primer plano.

## 1.3.0

### Novedades

- **Lanzadera** (Ctrl+Mayús pulsadas y soltadas solas; se puede cambiar en los ajustes). Una rueda nueva que no necesita archivos:
  - **Capturas de pantalla** de una región, de una ventana o de la pantalla completa. La pantalla se congela,
    se elige la zona arrastrando (o con un clic sobre una ventana) y, antes de confirmar, se ajusta con tiradores
    en esquinas y lados, moviéndola o con las flechas, viendo sus dimensiones en píxeles. Después se copia, se
    guarda como PNG en la carpeta de capturas o se abre en el editor. Funciona con varios monitores.
  - **Programas** que elige el usuario (`.exe` o accesos directos del menú Inicio), hasta siete, con su icono.
    Clic derecho para quitarlos o abrir su ubicación.

### Correcciones

- **SVG con rellenos de patrón, máscaras o CSS.** Los SVG se dibujan ahora con lunasvg en lugar de Direct2D, que
  no admite `<pattern>`, `<mask>`, `<marker>` ni las reglas de `<style>`: los rellenos de patrón (por ejemplo,
  cables a rayas) salían en negro y esas otras partes se perdían. lunasvg también dibuja el texto. Direct2D queda
  como respaldo si lunasvg no puede abrir el archivo.

## 1.2.0

### Novedades

- **Escalar imágenes** (rueda de herramientas de imagen, botón **ESCALAR**). Abre el editor en la nueva pestaña
  **Tamaño**, que agranda o reduce la imagen a mano arrastrando los tiradores del marco: las esquinas escalan
  manteniendo la proporción y los lados estiran o encogen solo el ancho o el alto. También tiene un deslizador
  (10 % a 400 %) y porcentajes fijos (25, 50, 75, 150, 200 y 400 %), y muestra el tamaño final en píxeles. Se combina con el resto del editor: si hay recorte,
  se escala la zona recortada.
- **Convertir SVG a imagen.** Los archivos `.svg` se tratan como imágenes: se pueden pasar a JPG, PNG, WEBP, HEIC,
  TIFF, AVIF, BMP, PDF y DOCX y usar con las herramientas de imagen. Se dibujan con Direct2D a 2048 px por el lado
  largo (hasta 8192 si el SVG es mayor). El texto (`<text>`/`<tspan>`), que Direct2D descarta, se dibuja aparte
  con DirectWrite respetando posición, transformaciones, color, fuente y alineación; las fuentes de Linux habituales
  (Liberation, DejaVu) se sustituyen por sus equivalentes de Windows.

## 1.1.0

### Novedades

- **Enviar a otro dispositivo** (rueda de herramientas, cualquier archivo o carpeta). Abre una ventana que comparte
  los archivos mientras está abierta:
  - **Enlace y código QR:** FileTools levanta un pequeño servidor web en el PC. Escanea el QR con la cámara del
    móvil o abre el enlace en cualquier dispositivo de la misma red (Wi-Fi o cable) y descarga los archivos desde
    una página con vista previa de las imágenes. El enlace lleva una clave aleatoria y deja de funcionar al pulsar
    **Detener**. Las carpetas se envían como ZIP, se ve el progreso de cada descarga y **Cambiar de red** elige la
    dirección si el PC tiene varias.
  - **Bluetooth…** abre el asistente de Windows con los archivos ya elegidos.
  - **Compartir…** abre el panel Compartir de Windows (Uso compartido cercano).
- **Ventana de ajustes.** Se abre con **Ctrl+Alt+S**, con un clic en el icono de la bandeja o volviendo a abrir
  `FileTools.exe`. Reúne dónde guardar los resultados, la calidad, iniciar con Windows, los avisos, el estado de
  ffmpeg y ExifTool (con **Elegir…** para indicar `exiftool.exe`), los atajos de teclado, **Cerrar tarjetas
  flotantes** y **Salir de FileTools**. Los cambios se guardan al momento.
- **Atajos de teclado configurables.** El de la rueda (Ctrl+Alt+Espacio) y el de los ajustes (Ctrl+Alt+S) se pueden
  cambiar: clic en el atajo y pulsar la nueva combinación. Si otra aplicación ya la usa, se mantiene la anterior, y
  **Restablecer** vuelve al atajo por defecto.
- **Calidad 100 %, ahora por defecto.** Al convertir, WEBP y AVIF se guardan sin pérdida (píxeles idénticos) y JPG y
  HEIC a calidad máxima (JPG sin submuestreo de color). Quien ya tenía otra calidad elegida la conserva.
- **Avisos opcionales:** se puede desactivar la notificación al terminar una tarea en segundo plano (los errores se
  siguen avisando).
- Línea de comandos: `--send <archivos…>` abre la ventana de enviar y `--settings` abre los ajustes.

### Mejoras

- Texto más suave y legible, letra algo más grande, bordes nítidos y curvas más finas en las ventanas de ajustes,
  enviar e información.
- Las píldoras azules (opción elegida, botones principales) ya no muestran una línea en el medio.
- El menú de la bandeja empieza por **Ajustes…** y muestra el atajo elegido; el clic izquierdo en el icono abre los
  ajustes.

### Correcciones

- Al abrir un AVIF con transparencia (por ejemplo, para convertirlo a PNG) se perdía el fondo transparente.

## 1.0.0

Primera versión.
