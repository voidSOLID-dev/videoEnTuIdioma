#pragma once
// ============================================================================
// dominio/Segmento.h
// ----------------------------------------------------------------------------
// Un Segmento es una frase con sus tiempos de inicio y fin. Es la unidad de
// trabajo de todo el doblaje: se traduce, se sintetiza y se coloca en su
// tiempo original. Venga de subtitulos o de Whisper, el resto del flujo
// solo conoce Segmentos: esa es la frontera que permite cambiar la fuente
// del texto sin tocar traduccion, voz ni mezcla.
// ============================================================================
#include <QString>

struct Segmento {
    qint64 inicioMs = 0;
    qint64 finMs = 0;
    QString textoOriginal;
    QString textoTraducido;
    QString archivoDeAudio;
    qint64 duracionDelAudioMs = 0;
    int intentosDeTraduccion = 0;
    bool resintetizado = false;
};

// Regla del dominio: el texto de error de un proveedor NO es una traduccion
// y jamas debe guardarse ni sintetizarse. Vive aqui, no en la vista, para
// que ninguna capa pueda violarla.
inline bool esErrorDeProveedor(const QString &texto) {
    return texto.contains("[ERROR]") || texto.contains("Rate limiting") ||
           texto.contains("rate limiting");
}
