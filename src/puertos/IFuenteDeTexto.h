#pragma once
// ============================================================================
// puertos/IFuenteDeTexto.h  --  API del puerto "fuente de texto"
// ----------------------------------------------------------------------------
// Principio abierto/cerrado: el flujo esta CERRADO a modificacion y ABIERTO
// a extension. Una fuente de texto nueva (por ejemplo, subtitulos de otro
// sitio, o Whisper con otro motor) se agrega creando una clase que cumpla
// esta API y registrandola en RegistroDeFuentesDeTexto; el orquestador no
// se toca.
//
// API que debe cumplir toda fuente de texto:
//   nombre()          Identificador estable, usado en etiquetas de archivo.
//   etiqueta()        Procedencia que llevaran los archivos que produzca.
//   descripcion()     Texto para mostrar en la interfaz.
//   requiereModelo()  true si necesita descargar un modelo antes de trabajar.
//
// La obtencion en si (descargar subtitulos, transcribir) la ejecuta la
// etapa correspondiente usando procesos externos; este puerto declara el
// contrato y la identidad de la fuente, que es lo que el resto del sistema
// necesita para decidir compatibilidad y reuso de archivos.
// ============================================================================
#include <QString>

class IFuenteDeTexto {
public:
    virtual ~IFuenteDeTexto() = default;
    virtual QString nombre() const = 0;
    virtual QString etiqueta() const = 0;
    virtual QString descripcion() const = 0;
    virtual bool requiereModelo() const = 0;
};
