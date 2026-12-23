#pragma once
// ============================================================================
// dominio/Tema.h -- plantilla de colores como objeto de valor
// ----------------------------------------------------------------------------
// Roles semanticos, no colores sueltos: la vista QML solo conoce roles
// (fondo, superficie, texto, acento, exito, aviso, error) y cada plantilla
// les da valores. Tres de fabrica y las del usuario en
// ~/.config/video-en-tu-idioma/temas/*.json, listadas automaticamente.
// ============================================================================
#include <QString>

struct Tema {
    QString nombre;
    QString fondo;
    QString superficie;
    QString superficieSuave;
    QString texto;
    QString textoSuave;
    QString acento;
    QString sobreAcento;
    QString exito;
    QString aviso;
    QString error;
    QString borde;
};

inline Tema temaPredeterminado() {
    // Oscura azulada con acento calido: contraste agradable para ojos cansados.
    return {"Predeterminada", "#101826", "#1B2740", "#243352", "#F2F5FA", "#A9B8D0",
            "#FFB454", "#1A1206", "#4ADE80", "#FACC15", "#F87171", "#33477A"};
}
inline Tema temaClaroAltoContraste() {
    return {"Clara alto contraste", "#FFFFFF", "#F1F5F9", "#E2E8F0", "#0B1220", "#334155",
            "#B45309", "#FFFFFF", "#15803D", "#A16207", "#B91C1C", "#94A3B8"};
}
inline Tema temaCineCalido() {
    // Oscura calida tipo cine, para ver el resultado de noche.
    return {"Cine calida", "#17110D", "#261B13", "#33241A", "#FAF3E8", "#CBB79F",
            "#E8833A", "#1D1005", "#7FB069", "#E0B458", "#E4572E", "#4A3423"};
}
