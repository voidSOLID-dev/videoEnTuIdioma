#pragma once
// ============================================================================
// dominio/Perfil.h
// ----------------------------------------------------------------------------
// Un Perfil declara TODO lo que cambia entre configuraciones: fuente del
// texto, modelo Whisper, altura del video, hilos y beam. El flujo de doblaje
// no cambia; solo cambian estos valores.
//
// Decision: el perfil es un dato del dominio, sin Qt ni herramientas
// externas, para poder guardarlo, compararlo y etiquetar archivos con el
// sin arrastrar la interfaz grafica.
// ============================================================================
#include <QString>

struct Perfil {
    QString nombre;
    QString formatoDeDescarga;
    QString modeloWhisper;
    QString archivoDelModelo;
    int hilos = 2;
    int beam = 1;
    bool usaSubtitulos = true;
    int altura = 480;  // 0 = maxima disponible
    int velocidadDeReproduccion = 100;  // porcentaje optimo elegido por el usuario
    QString algoritmoDeAudio = "resintesis";  // plugin del registro, por nombre
    QString formatoSalida = "mkv";  // "mkv" copia el video; "mp4" recodifica H.264+AAC
    bool soloVoz = true;  // true: sin audio original; false: original atenuado de fondo

    // Etiqueta de procedencia de la descarga: video-h480, video-hmax.
    QString etiquetaDeDescarga() const {
        return altura > 0 ? QString("h%1").arg(altura) : "hmax";
    }
    // Etiqueta de procedencia del texto: subtitulos o whisper-<modelo>.
    QString etiquetaDeTexto() const {
        return usaSubtitulos ? "subtitulos" : "whisper-" + modeloWhisper;
    }
};

inline Perfil perfilConferencia() {
    // Predeterminado: una sola persona hablando, velocidad 100% y el
    // algoritmo de conferencia que aprovecha las pausas entre frases.
    return {"Conferencia", "", "base", "ggml-base.bin", 2, 1, true, 480, 100, "video-espera", "mkv", true};
}
inline Perfil perfilBajoDell() {
    return {"Bajo - Dell", "", "base", "ggml-base.bin", 2, 1, true, 480, 100, "resintesis"};
}
inline Perfil perfilAltoWorkstation() {
    return {"Alto - Workstation", "", "large-v3", "ggml-large-v3.bin", 8, 5, false, 0, 90, "resintesis"};
}
