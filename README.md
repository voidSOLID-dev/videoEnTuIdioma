# videoEnTuIdioma

> **Proyecto realizado con IA.** El codigo fue generado por Muse, el
> agente personal de Meta, bajo la direccion de Roberto: los requisitos,
> las decisiones de diseno, las correcciones de rumbo y las pruebas son
> suyas. Roberto compilo y probo cada version en su Dell con Arch Linux
> y LXQt, reportando errores con fotos de pantalla; nada se compilo ni
> se probo en la maquina de la IA.
>
> **Estado: en pausa** hasta tener un equipo mas potente. El programa
> dobla conferencias completas, pero en la Dell actual (Intel Pentium)
> los limites de los proveedores de traduccion y la recodificacion MP4
> hacen los doblajes largos lentos.
>
> Documentacion en `docs/`:
> - [Requisitos, dificultades y decisiones](docs/requisitos-dificultades-decisiones.pdf)
> - [Poster del flujo de decisiones](docs/poster-flujo-tecnico.pdf)
>   (tambien en [PostScript](docs/poster-flujo-tecnico.ps))
> - [Explicacion tecnica por indice](docs/texto-indices-a5.pdf)

Aplicacion Qt 6 en C++ para descargar un video de YouTube, transcribirlo con
Whisper, traducirlo al espanol, sintetizar la voz mexicana elegida y mezclar
el doblaje en los tiempos originales.

Para compilarlo por primera vez, con instalacion de dependencias y
configuracion del entorno paso a paso, ver `PASOS-PRIMERA-VEZ.txt`.
El codigo en `src/main.cpp` lleva comentarios de que hace cada etapa
y por que se tomaron las decisiones de diseno.

## Perfiles de calidad

### Bajo - Dell

- Video hasta 480p.
- Whisper `base`.
- 2 hilos y beam 1.
- Pensado para una Dell modesta. Aun asi, transcribir un video largo puede
  tardar mas que la duracion del video.

### Alto - Workstation

- Mejor video y audio disponibles.
- Whisper `large-v3`.
- 8 hilos y beam 5.
- Pensado para una workstation con CPU fuerte o GPU compatible con
  whisper.cpp.

El modelo Whisper se descarga la primera vez a:

```text
~/.local/share/video-en-tu-idioma/models/
```

## Dependencias

- yt-dlp
- FFmpeg
- whisper-cli, de whisper.cpp
- edge-tts, voces `es-MX-JorgeNeural` y `es-MX-DaliaNeural`
- translate-shell (`trans`), traduccion en linea ligera
- curl
- Qt 6 Quick/QML (en Arch: qt6-base y qt6-declarative) y CMake; la GUI es QML estilo kiosko a pantalla completa

En Arch Linux:

```bash
bash instalar-dependencias-arch.sh
```

El paquete oficial de Arch se llama `whisper-cpp` (con guion) y ya viene
incluido en el script; no hace falta AUR.

## Compilar

```bash
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build -j
./build/videoEnTuIdioma
```

## Flujo interno

1. Descarga el video con yt-dlp segun el perfil.
2. Extrae WAV mono de 16 kHz con FFmpeg.
3. Comprueba que el WAV no este vacio antes de pasarlo a Whisper.
4. Transcribe con whisper-cli y genera SRT con tiempos.
5. Traduce cada segmento de ingles a espanol con translate-shell.
6. Sintetiza cada segmento con edge-tts.
7. Retrasa cada segmento a su tiempo original y mezcla con FFmpeg.
8. Une el audio doblado con el video en `video_doblado.mkv`.

## Sobre el error anterior

El error `open() got an unexpected keyword argument 'metadata_errors'` no es
un error de falta de recursos. Es una incompatibilidad de API entre
bibliotecas de Python, tipicamente al cargar audio con una version de
torchaudio que no acepta ese argumento. Ademas, en la foto el WAV aparecia
con 0 bytes, asi que la extraccion de audio tampoco habia producido un
archivo valido.

Esta version evita esa ruta: FFmpeg produce el WAV, se valida su tamano y
whisper.cpp lo transcribe como proceso externo.

## Trabajos y retomar

Cada doblaje crea su carpeta en `<salida>/trabajos/<fecha-hora>/` con
`estado.json`, el video, el audio, la transcripcion, las traducciones
y los segmentos de voz. El boton **Retomar trabajo...** lista esos
trabajos con su etapa y continua desde el ultimo punto de control:
no se repite lo ya descargado, transcrito, traducido ni sintetizado.

## Limites conocidos

- La traduccion configurada es ingles -> espanol.
- La sincronia es por segmento; si la voz espanola dura mas que el segmento
  original, puede solaparse con el siguiente.
- edge-tts y translate-shell necesitan internet.
- Se evito Argos Translate en el perfil de la Dell porque arrastra PyTorch y varios GB.
- El perfil alto descarga un modelo grande y puede tardar mucho sin GPU.


Velocidad y legibilidad:
El audio doblado se acelera por un factor uniforme calculado con el
percentil 90 de lo que cada frase necesitaria para caber en su tiempo,
entre 1.00 y 1.33. Reproduce el video al porcentaje inverso que la
aplicacion indica (100 / factor, nunca menos de 75%) y la voz se
escucha a su velocidad natural, sin encimes y sin recodificar el video.
El archivo final queda en la raiz de la carpeta de salida, con el
titulo del video traducido al espanol.

## Licencia

GPL-2.0. Ver el archivo LICENSE del repositorio.

## Interfaz QML kiosko y plantillas de colores

La GUI es QML a pantalla completa, con controles grandes ordenados por
flujo de trabajo: entrada, accion principal, progreso/registro y
resultado. Cancelar y Retomar siempre estan visibles.

Plantillas de colores de fabrica: Predeterminada (oscura azulada, acento
calido), Clara alto contraste y Cine calida. Para crear una propia, copia
`temas-ejemplo/ejemplo.json` a `~/.config/video-en-tu-idioma/temas/` con
otro nombre y edita los roles de color; aparecera sola en el selector.

## Aprendido del doblaje real (conferencia larga)

- **Frases completas antes de traducir:** los subtitulos cortan las
  oraciones en fragmentos y traducir fragmentos da espanol torcido.
  Los segmentos consecutivos se agrupan hasta puntuacion final, pausa
  larga (>1.5 s), 220 caracteres o 25 s; el grupo conserva el inicio
  del primero y el fin del ultimo. Las anotaciones sonoras
  ([Applause], [Music]) actuan como frontera y no se doblan. Las
  traducciones y audios llevan etiqueta `-frases` para no reusar
  archivos de indices incompatibles al retomar.
- **Formato de salida MKV o MP4:** MKV copia el video sin recodificar;
  MP4 recodifica a H.264+AAC con faststart y lo reproduce todo
  (celular, Drive). Se elige en la GUI y se guarda en el perfil.
- **Solo voz:** casilla "Solo voz (sin audio original)", encendida por
  defecto en Conferencia. Apagada, el audio original suena atenuado
  (12%) de fondo bajo la voz doblada.
- **Validacion de salida:** antes de entregar, ffprobe comprueba pista
  de video y de audio, duraciones y tamano; el resumen va al panel y
  al .txt de decisiones junto al video. Si falla, error claro sin
  borrar el trabajo.
