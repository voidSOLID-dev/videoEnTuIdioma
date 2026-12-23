#pragma once
// ============================================================================
// infraestructura/FuentesDeTexto.h
// ----------------------------------------------------------------------------
// Adaptadores concretos del puerto IFuenteDeTexto. Cada uno es un "plugin":
// conoce su herramienta (yt-dlp para subtitulos, whisper-cli para Whisper)
// y declara su etiqueta de procedencia. Agregar una fuente nueva es agregar
// una clase aqui y registrarla; nada mas cambia.
// ============================================================================
#include "puertos/IFuenteDeTexto.h"

class FuenteSubtitulosYouTube : public IFuenteDeTexto {
public:
    QString nombre() const override { return "subtitulos"; }
    QString etiqueta() const override { return "subtitulos"; }
    QString descripcion() const override {
        return "Subtitulos de YouTube, espanol primero (Whisper base si no hay)";
    }
    bool requiereModelo() const override { return false; }
};

class FuenteWhisper : public IFuenteDeTexto {
public:
    explicit FuenteWhisper(QString modelo) : modelo_(std::move(modelo)) {}
    QString nombre() const override { return "whisper"; }
    QString etiqueta() const override { return "whisper-" + modelo_; }
    QString descripcion() const override { return "Whisper " + modelo_; }
    bool requiereModelo() const override { return true; }
private:
    QString modelo_;
};
