# Arquitectura de videoEnTuIdioma

La estructura de carpetas grita el proposito del programa, al estilo de
Robert C. Martin: al abrir `src/` se lee que esto dobla videos, no que es
"una aplicacion Qt".

```
src/
  dominio/          Perfil, Segmento, Tema. Entidades, objetos de valor y
                    reglas (p. ej. un error de proveedor no es traduccion).
  puertos/          APIs: IFuenteDeTexto, IAlgoritmoDeAudio. Contratos.
  aplicacion/       ControladorDeDoblaje (caso de uso "doblar un video") y
                    registros de plugins.
  infraestructura/  Adaptadores concretos: subtitulos de YouTube, Whisper,
                    algoritmos de audio. Las herramientas externas
                    (yt-dlp, whisper-cli, translate-shell, edge-tts,
                    FFmpeg) viven como procesos, no como bibliotecas.
  presentacion/     VistaModeloDoblaje (ViewModel, MVVM) y vista QML
                    kiosko a pantalla completa en presentacion/qml/.
  main.cpp          Solo arranca Qt Quick y carga la vista.
```

## MVVM y DDD pragmatico

- La vista QML es tonta: enlaza propiedades `Q_PROPERTY` del ViewModel,
  pinta con roles semanticos del tema y reenvia clics como comandos.
  No sabe de yt-dlp, Whisper ni proveedores.
- El ViewModel traduce estado y comandos entre la vista y el controlador
  de aplicacion; tambien carga las plantillas de colores.
- El controlador de aplicacion orquesta el flujo completo y emite senales
  de estado, registro y mensajes. Antes esta logica vivia en la ventana
  Widgets; en la conversion QML se extrajo sin cambiar el comportamiento:
  perfiles, plugins, trabajos retomables, diagnostico/descanso de
  proveedores, mezcla por lotes y SMPlayer siguen igual.
- El dominio guarda las reglas que no deben violarse, como
  `esErrorDeProveedor()`: el texto de error de un servicio jamas se
  guarda ni se sintetiza como traduccion.

Honestidad sobre el estado actual: el flujo sigue siendo una clase
orquestadora grande en aplicacion/. El siguiente paso DDD seria partirla
en casos de uso por etapa (descargar, transcribir, traducir, sintetizar,
mezclar) detras de puertos nuevos (ITraductor, ISintetizadorDeVoz,
IDescargador, IMezclador), con `TrabajoDeDoblaje` como raiz del agregado.
Se hara por estrangulamiento, compilando en cada paso, no por reescritura.

## Principios SOLID, donde se ve cada uno

- **Responsabilidad unica:** cada carpeta y cada etapa hacen una cosa.
  La presentacion no sabe de yt-dlp; el dominio no sabe de la vista.
- **Abierto/cerrado:** fuentes de texto y algoritmos de audio entran como
  plugins por su puerto y su registro, sin tocar el orquestador ni la GUI.
- **Sustitucion de Liskov:** cualquier fuente registrada puede sustituir
  a otra; el flujo solo conoce Segmentos con tiempos.
- **Segregacion de interfaces:** cada puerto declara solo lo que el flujo
  necesita.
- **Inversion de dependencias:** el flujo depende de la API del puerto,
  no de la herramienta concreta.

## Plugins

Fuentes de texto (`IFuenteDeTexto`) y algoritmos de audio
(`IAlgoritmoDeAudio`: video-espera, conferencia, re-sintesis, rubberband,
atempo, sin ajuste) se registran en orden de recomendacion; la GUI los
lista desde el registro. El perfil Conferencia, predeterminado, usa
video-espera: la voz nunca se apura y el video se estira en sus marcas
de tiempo sin recodificar.

## Plantillas de colores

Un `Tema` es un objeto de valor con roles semanticos: fondo, superficie,
superficieSuave, texto, textoSuave, acento, sobreAcento, exito, aviso,
error y borde. Tres de fabrica: Predeterminada (oscura azulada, acento
calido), Clara alto contraste y Cine calida. El usuario crea las suyas
como JSON en `~/.config/video-en-tu-idioma/temas/*.json` con esos roles;
se listan automaticamente en el selector. Hay un ejemplo en
`temas-ejemplo/ejemplo.json`. Cambiar de plantilla no toca la logica.

## Decisiones del doblaje real

- **Agrupacion en frases** (`agruparEnFrases` en el controlador, tras
  parsear el SRT venga de subtitulos o de Whisper, antes de traducir):
  unir hasta puntuacion final, pausa >1.5 s, 220 caracteres o 25 s;
  inicio del primero y fin del ultimo; anotaciones sonoras como
  frontera descartada. Procedencia: etiqueta `-frases` en traducciones
  y audios de segmento, porque los indices cambian y reusar archivos
  de fragmentos seria incorrecto al retomar.
- **Formato de salida** en el `Perfil` (`formatoSalida`, `soloVoz`):
  MKV copia video; MP4 recodifica H.264 (veryfast, crf 23, yuv420p,
  faststart) + AAC. Solo voz encendida no mapea el audio original;
  apagada lo mezcla atenuado al 12%.
- **Validacion de salida** con ffprobe antes de declarar terminado:
  codecs, duraciones de video/audio, diferencia tolerada y tamano;
  resumen en panel y en el .txt de decisiones; fallo = error claro
  conservando trabajo y archivo (`validacion-fallida` en estado.json).
