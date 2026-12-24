# videoEnTuIdioma — Requisitos, dificultades y decisiones

> Versión en texto del PDF `requisitos-dificultades-decisiones.pdf`, para que la documentación viva en el repositorio y se lea directamente en GitHub. El contenido es el mismo; solo se actualizó el cierre del punto 5, porque el primer commit ya se hizo.

## 1. Qué es este proyecto

videoEnTuIdioma es una aplicación de escritorio en C++ con Qt 6 que dobla videos de YouTube al español mexicano: descarga el video, obtiene el texto con tiempos (subtítulos de YouTube o transcripción local con Whisper), lo traduce, sintetiza la voz mexicana elegida (Jorge o Dalia) y mezcla el doblaje en los tiempos originales, entregando un MKV o MP4 con un .txt que documenta las decisiones de calidad.

### Realización con inteligencia artificial

Este proyecto se realizó con IA: el código fue generado por Muse, el agente personal de Meta, trabajando bajo la dirección de Roberto. Los requisitos, las decisiones de diseño, las correcciones de rumbo y las pruebas son de Roberto: él definió qué debía hacer el programa, cómo debía verse y comportarse, y compiló y probó cada versión en su Dell con Arch Linux y LXQt, reportando errores con fotos de pantalla. La IA escribió el código y la documentación; Roberto lo verificó en hardware real. Nada de esto se compiló ni se probó en la máquina de la IA.

## 2. Requisitos

Los requisitos, tal como Roberto los fue fijando: (a) doblar conferencias técnicas largas, de una sola voz, al español mexicano con voz natural, sin apurar al ponente; (b) audio final solo con voz, sin otros sonidos, como opción explícita; (c) funcionar en una Dell modesta con Intel Pentium y Arch Linux, sin GPU; (d) perfiles de calidad según la máquina (Conferencia, Bajo-Dell, Alto-Workstation y perfiles guardados); (e) trabajos retomables sin preguntas y sin re-descargar lo ya hecho; (f) visibilidad explícita: el panel muestra en vivo la traducción, quién la tradujo y el diagnóstico de cada proveedor; (g) interfaz QML estilo kiosko a pantalla completa, controles grandes, plantillas de colores, también creables por el usuario; (h) arquitectura limpia: dominio, puertos, aplicación, infraestructura y presentación (MVVM), con plugins para fuentes de texto y algoritmos de audio; (i) salida reproducible en el celular y en Drive, además del MKV; (j) validación del archivo final antes de entregarlo; (k) código comentado que documenta las decisiones donde se toman.

## 3. Dificultades y cómo se decidió solucionarlas

### La aplicación original fallaba

La primera versión, en Python, moría con «open() got an unexpected keyword argument 'metadata_errors'» y un WAV de 0 bytes. No era falta de recursos: era incompatibilidad de API entre bibliotecas y una extracción de audio fallida. Decisión: reescribir en C++/Qt 6 con herramientas externas como procesos (yt-dlp, FFmpeg, whisper-cli, edge-tts, translate-shell), validando cada archivo intermedio antes de usarlo.

### La Dell es modesta

Un Pentium sin GPU transcribe con Whisper base muy lento (una conferencia de 5:37 tomó 27 minutos) y Argos Translate con PyTorch chocó con el límite de /tmp en RAM. Decisión: perfil Conferencia con subtítulos de YouTube primero y Whisper solo como respaldo; 480p; un solo trabajador de traducción; nada que arrastre PyTorch. El traductor local ligero (Argos sobre CTranslate2) queda como trabajo futuro.

### Los proveedores de traducción limitan

Google, Bing y Yandex aplican rate limiting y, peor, translate-shell puede salir con código 0 entregando el texto del error, que llegó a guardarse y sintetizarse como si fuera traducción. Decisión: un error de proveedor jamás es una traducción (regla en el dominio); diagnóstico al primer error y descanso de 20 minutos por proveedor; rotación Google, Bing, Yandex y MyMemory; si todos descansan, esperar y revisar en vez de martillar. Al retomar, las traducciones contaminadas se purgan y su audio se rehace.

### Traducir fragmentos da español torcido

Los subtítulos cortan las oraciones y traducir fragmentos produce frases rotas. Decisión: agrupar segmentos en frases completas antes de traducir (puntuación final, pausa, tamaño), con etiqueta de procedencia -frases para no reusar archivos de índices incompatibles al retomar.

### El audio se degradaba

La voz sonaba con vaivén de tono: el culpable principal era atempo por frase con factores variables, no el número de pasos. Decisión: algoritmos de audio como plugins en orden de recomendación; el predeterminado de Conferencia es video-espera, propuesta de Roberto: la voz nunca se apura y el video se estira por marcas de tiempo sin recodificar. Mezcla y mux en una sola pasada, AAC 192 kbps codificado una vez.

### La mezcla de 1384 entradas falló

Abrir todos los segmentos como entradas de FFmpeg a la vez reventó la mezcla de una conferencia larga, y un segmento inválido la tumbaba. Decisión: mezcla por lotes de 60 a WAV parciales sin pérdida, validación de cada segmento con ffprobe y sustitución por silencio si es inválido; FFmpeg siempre con -hide_banner -loglevel error para no inundar el registro.

### La lógica vivía en la ventana

La ventana Widgets era una clase dios, contra MVVM y DDD. Decisión: extraer ControladorDeDoblaje a la capa de aplicación y una vista QML kiosko con ViewModel, sin cambiar el comportamiento; el dominio guarda las reglas y los plugins entran por puertos. Partir el orquestador en casos de uso queda pendiente, por estrangulamiento, no por reescritura.

### Errores de moc y Q_OBJECT

Al convertir a QML, el enlazador no encontraba la vtable ni las señales del controlador: moc no procesaba un encabezado con la implementación completa. Decisión: quitar Q_OBJECT y las señales del controlador; notifica al ViewModel con callbacks std::function explícitos. Solo el ViewModel lleva Q_OBJECT.

### La GUI se cortaba y un clic cerraba la app

La columna izquierda no cabía en la pantalla de la Dell y el botón Iniciar cerraba el programa: una variable url se inicializaba desde sí misma, comportamiento indefinido. Decisión: columna con desplazamiento, botones cortos («Iniciar», «Retomar...», solo el icono de reproducir) y corrección de la variable. Lección registrada: verificar antes de afirmar que algo está arreglado.

### Drive no reproduce el MKV

El doblaje entregado en MKV con AV1 se quedaba «procesando» en Drive y el celular. Decisión: selector de formato de salida; MP4 H.264+AAC con faststart para reproducir en cualquier parte, MKV sin recodificar para la Dell.

## 4. Estado actual

El programa dobla conferencias completas en la Dell: descarga, subtítulos o Whisper, agrupación en frases, traducción con rotación y diagnóstico, síntesis Jorge/Dalia, algoritmos de audio con video-espera predeterminado en Conferencia, solo voz, mezcla por lotes, salida MKV/MP4 y validación ffprobe, con trabajos retomables y registro en vivo con línea de proveedor. La interfaz QML kiosko con tres plantillas y temas de usuario funciona a pantalla completa. Queda en pausa por decisión de Roberto, hasta tener un equipo más potente: en la Dell actual los límites de proveedores y la recodificación MP4 hacen los doblajes largos lentos, aunque el flujo ya no se detiene.

## 5. Qué queda pendiente

Para cuando haya equipo más potente: partir ControladorDeDoblaje en casos de uso DDD con puertos ITraductor, ISintetizadorDeVoz, IDescargador e IMezclador; traductor local ligero o clave propia de DeepL para dejar de depender de límites ajenos; Whisper large-v3 y video de mayor altura en el perfil Alto; modo consola opcional; estiramiento de video por segmento en vez de global. El código ya está publicado en GitHub (voidSOLID-dev/videoEnTuIdioma, público, GPL-2.0), con el proyecto en pausa.
