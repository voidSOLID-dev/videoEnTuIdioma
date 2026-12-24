# videoEnTuIdioma — Explicación técnica por índice

Texto compañero del [diagrama de flujo](flujo-de-decisiones.md). Cada índice [n] del diagrama se explica aquí con su índice como prefijo. Proyecto realizado con IA (Muse, de Meta) bajo dirección de Roberto: requisitos, decisiones de diseño y pruebas suyas; código generado por IA y compilado y probado por él en su Dell con Arch Linux.

> Versión en texto del PDF `texto-indices-a5.pdf`, para que la documentación viva en el repositorio y se lea directamente en GitHub.

## [1] Inicio

«Iniciar» crea un trabajo nuevo; «Retomar...» entra con la carpeta existente y reutiliza todo lo compatible, sin preguntas y sin re-descargar.

## [2] Vista QML kiosko (MVVM)

Pantalla completa, controles grandes ordenados por flujo. La vista QML es tonta: enlaza Q_PROPERTY del ViewModel y envía comandos; no conoce yt-dlp, Whisper ni proveedores.

## [3] Entradas

Enlace de YouTube, carpeta de salida, voz Jorge o Dalia (es-MX), formato de salida MKV o MP4, casilla «Solo voz» y plantilla de colores.

## [4] Plantillas de colores

Tema es un objeto de valor del dominio con roles semánticos (fondo, superficie, texto, acento, éxito, aviso, error). De fábrica: Predeterminada, Clara alto contraste y Cine. Las del usuario viven como JSON en ~/.config/video-en-tu-idioma/temas/ y aparecen solas en el selector.

## [5] Perfil activo

Conferencia (predeterminado: una voz, subtítulos primero, 480p, 100%, algoritmo video-espera), Bajo-Dell, Alto-Workstation o guardado por el usuario. El perfil guarda fuente de texto, modelo, altura, hilos, beam, velocidad, algoritmo, formato y solo-voz.

## [6] Selección de plugins

Dos registros en aplicación: fuentes de texto (IFuenteDeTexto) y algoritmos de audio (IAlgoritmoDeAudio). La GUI lista lo registrado en orden de recomendación; agregar un plugin es registrar una clase nueva, sin tocar GUI ni flujo (abierto/cerrado).

## [7] ¿Enlace y carpeta válidos?

Si no, diálogo QML de aviso y se vuelve a corregir, sin perder lo escrito.

## [8] ¿Herramientas en PATH?

yt-dlp, ffmpeg, ffprobe, whisper-cli, edge-tts, trans y curl. Si falta alguna, se avisa cuál antes de empezar.

## [9] Carpeta del trabajo

<salida>/trabajos/AAAAMMDD-HHMMSS/ con estado.json. Archivos con procedencia en el nombre (video-h480, transcript-subtitulos, segmento-...-frases-jorge-00007): al retomar se sabe qué se puede reusar.

## [10] ¿Trabajo retomado compatible?

Si el video, la transcripción, las traducciones o los audios existentes coinciden con la configuración actual, se reutilizan. YouTube solo se toca si falta video o subtítulos: así se evitan los límites HTTP 429 por peticiones repetidas.

## [11] Título y metadatos

yt-dlp obtiene título y duración; el título se traduce al español y dará nombre al archivo final.

## [12] Descarga del video

Según la altura del perfil (Conferencia/Bajo: 480p). Se valida existencia y tamaño antes de seguir.

## [13] Fuente de texto

Según el perfil: subtítulos de YouTube (español primero; si son en español se salta la traducción) o Whisper local como respaldo.

## [14] Subtítulos

Descarga con --ignore-errors y pausa entre peticiones. Las anotaciones sonoras ([Applause], [Music]) se filtran: no se doblan.

## [15] Whisper

FFmpeg extrae WAV mono 16 kHz y se valida que no esté vacío; whisper-cli transcribe a SRT con tiempos. Modelo según perfil (base en Dell, large-v3 en workstation).

## [16] Agrupación en frases

Los segmentos consecutivos se unen hasta puntuación final, pausa mayor de 1.5 s, 220 caracteres o 25 s. Traducir frases completas da mejor español que traducir fragmentos cortados. El grupo conserva el inicio del primero y el fin del último.

## [17] ¿Ya en español?

Si los subtítulos venían en español, el texto es su propia traducción y la etapa siguiente se salta.

## [18] Traducción con rotación

Un solo trabajador, pausa de 700 ms entre frases. Rotación Google, Bing, Yandex y MyMemory. Cada traducción se guarda al llegar, para retomar a mitad.

## [19] Diagnóstico y descanso

Al primer error de límite, el proveedor queda en descanso 20 minutos y se sigue con el siguiente. Si todos descansan, se espera 60 s y se revisa, sin martillar ni rendirse. Un error de proveedor jamás se guarda como traducción (regla del dominio).

## [20] Línea de proveedor

Debajo de cada frase traducida, el registro muestra en tono más claro «proveedor: google/bing/yandex/mymemory»: visibilidad explícita de quién trabaja y quién descansa.

## [21] Síntesis de voz

edge-tts, Jorge o Dalia, ritmo natural. El texto se limpia de URL y símbolos; un segmento que falla se vuelve silencio en vez de tumbar el trabajo.

## [22] Medición

ffprobe mide la duración real de cada frase sintetizada; un audio inválido o vacío se sustituye por silencio de su duración.

## [23] Selección de algoritmo de audio

Del registro de plugins, en orden de recomendación: video-espera (predeterminado en Conferencia), Conferencia, re-síntesis, Rubberband, atempo por frase y sin ajuste.

## [24] video-espera

La voz nunca se apura ni se re-sintetiza: cada frase empieza en su tiempo original o cuando terminó la anterior. El video se estira por marcas de tiempo (-itsscale) sin recodificar, en la proporción total que creció el audio.

## [25] Re-síntesis si no cabe

En los algoritmos que lo requieren, una frase que no cabe en su hueco (ni usando la pausa siguiente) se vuelve a decir con edge-tts --rate, con prosodia nativa, en vez de estirar audio grabado.

## [26] Mezcla por lotes

Las frases se mezclan en lotes de 60 a WAV parciales sin pérdida y luego con el video en la pasada final: AAC 192 kbps codificado una sola vez. Nunca se abren miles de entradas a la vez.

## [27] Solo voz o fondo atenuado

Con «Solo voz» el audio final contiene únicamente la voz doblada. Sin ella, el audio original suena atenuado al 12% de fondo.

## [28] Formato de salida

MKV copia el video sin recodificar. MP4 recodifica H.264+AAC con faststart y lo reproduce todo (celular, Drive), a costa de tiempo de CPU.

## [29] Validación ffprobe

Antes de entregar: pista de video y de audio, duraciones que cierren y tamaño válido. El resumen va al panel y al .txt de decisiones; si falla, error claro sin borrar el trabajo.

## [30] Entrega

Archivo final en la raíz de la salida, con el título en español y un .txt del mismo nombre que documenta las decisiones de calidad. Botón de reproducir (SMPlayer) y fin.
