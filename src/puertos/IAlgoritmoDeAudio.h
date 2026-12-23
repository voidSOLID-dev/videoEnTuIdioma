#pragma once
// ============================================================================
// puertos/IAlgoritmoDeAudio.h -- API del puerto "algoritmo de audio"
// ----------------------------------------------------------------------------
// Abierto/cerrado: un algoritmo nuevo para ajustar el ritmo de las frases
// se agrega como plugin cumpliendo esta API y registrandolo en
// RegistroDeAlgoritmosDeAudio, en orden de recomendacion. La GUI lo lista
// solo; el flujo no se toca.
//
// API:
//   nombre()       Identificador estable, guardado en el perfil.
//   descripcion()  Texto para la lista de la GUI.
//   filtroDeRitmo(factor)  Filtro FFmpeg para acelerar una frase, o vacio
//                  si el algoritmo no usa filtro (re-sintesis, ninguno).
// ============================================================================
#include <QString>

class IAlgoritmoDeAudio {
public:
    virtual ~IAlgoritmoDeAudio() = default;
    virtual QString nombre() const = 0;
    virtual QString descripcion() const = 0;
    virtual QString filtroDeRitmo(double factor) const = 0;
};
