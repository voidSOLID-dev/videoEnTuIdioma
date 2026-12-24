# videoEnTuIdioma — Flujo de decisiones al iniciar un doblaje

QML/MVVM · perfiles · plugins · 4 proveedores con descanso · video-espera · mezcla por lotes · validación ffprobe.

Proyecto realizado con IA (Muse, de Meta) bajo dirección de Roberto. La explicación de cada índice está en [texto-indices.md](texto-indices.md); el póster de una sola hoja está en [PostScript](poster-flujo-tecnico.ps).

```mermaid
flowchart TD
    N1["[1] Inicio"]
    N2["[2] Vista QML kiosko (MVVM)"]
    N3["[3] Entradas"]
    N4["[4] Plantillas de colores"]
    N5["[5] Perfil activo"]
    N6["[6] Selección de plugins"]
    N7{"[7] ¿Enlace y carpeta válidos?"}
    N8{"[8] ¿Herramientas en PATH?"}
    N9["[9] Carpeta del trabajo"]
    N10{"[10] ¿Trabajo retomado compatible?"}
    N11["[11] Título y metadatos"]
    N12["[12] Descarga del video"]
    N13["[13] Fuente de texto"]
    N14["[14] Subtítulos"]
    N15["[15] Whisper"]
    N16["[16] Agrupación en frases"]
    N17{"[17] ¿Ya en español?"}
    N18["[18] Traducción con rotación"]
    N19["[19] Diagnóstico y descanso"]
    N20["[20] Línea de proveedor"]
    N21["[21] Síntesis de voz"]
    N22["[22] Medición"]
    N23["[23] Selección de algoritmo de audio"]
    N24["[24] video-espera"]
    N25["[25] Re-síntesis si no cabe"]
    N26["[26] Mezcla por lotes"]
    N27["[27] Solo voz o fondo atenuado"]
    N28["[28] Formato de salida"]
    N29["[29] Validación ffprobe"]
    N30["[30] Entrega"]
    N1 --> N2
    N2 --> N3
    N3 --> N4
    N4 --> N5
    N5 --> N6
    N6 --> N7
    N7 --> N8
    N8 --> N9
    N9 --> N10
    N10 --> N11
    N11 --> N12
    N12 --> N13
    N13 --> N14
    N14 --> N15
    N15 --> N16
    N16 --> N17
    N17 --> N18
    N18 --> N19
    N19 --> N20
    N20 --> N21
    N21 --> N22
    N22 --> N23
    N23 --> N24
    N24 --> N25
    N25 --> N26
    N26 --> N27
    N27 --> N28
    N28 --> N29
    N29 --> N30
```

## Índices

- [1] Inicio — [explicación](texto-indices.md)
- [2] Vista QML kiosko (MVVM) — [explicación](texto-indices.md)
- [3] Entradas — [explicación](texto-indices.md)
- [4] Plantillas de colores — [explicación](texto-indices.md)
- [5] Perfil activo — [explicación](texto-indices.md)
- [6] Selección de plugins — [explicación](texto-indices.md)
- [7] ¿Enlace y carpeta válidos? — [explicación](texto-indices.md)
- [8] ¿Herramientas en PATH? — [explicación](texto-indices.md)
- [9] Carpeta del trabajo — [explicación](texto-indices.md)
- [10] ¿Trabajo retomado compatible? — [explicación](texto-indices.md)
- [11] Título y metadatos — [explicación](texto-indices.md)
- [12] Descarga del video — [explicación](texto-indices.md)
- [13] Fuente de texto — [explicación](texto-indices.md)
- [14] Subtítulos — [explicación](texto-indices.md)
- [15] Whisper — [explicación](texto-indices.md)
- [16] Agrupación en frases — [explicación](texto-indices.md)
- [17] ¿Ya en español? — [explicación](texto-indices.md)
- [18] Traducción con rotación — [explicación](texto-indices.md)
- [19] Diagnóstico y descanso — [explicación](texto-indices.md)
- [20] Línea de proveedor — [explicación](texto-indices.md)
- [21] Síntesis de voz — [explicación](texto-indices.md)
- [22] Medición — [explicación](texto-indices.md)
- [23] Selección de algoritmo de audio — [explicación](texto-indices.md)
- [24] video-espera — [explicación](texto-indices.md)
- [25] Re-síntesis si no cabe — [explicación](texto-indices.md)
- [26] Mezcla por lotes — [explicación](texto-indices.md)
- [27] Solo voz o fondo atenuado — [explicación](texto-indices.md)
- [28] Formato de salida — [explicación](texto-indices.md)
- [29] Validación ffprobe — [explicación](texto-indices.md)
- [30] Entrega — [explicación](texto-indices.md)
