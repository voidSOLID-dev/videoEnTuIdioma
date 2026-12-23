#pragma once
// ============================================================================
// aplicacion/RegistroDeFuentesDeTexto.h
// ----------------------------------------------------------------------------
// Registro de plugins de fuente de texto. Es el unico lugar que conoce las
// fuentes concretas; el resto del sistema pide una fuente por nombre y
// trabaja contra la API IFuenteDeTexto.
//
// Para agregar una fuente nueva:
//   1. Crear su adaptador en infraestructura/ cumpliendo IFuenteDeTexto.
//   2. Registrarla aqui con registrar().
//   3. Nada mas: orquestador, traduccion, voz y mezcla no se tocan.
// ============================================================================
#include <QMap>
#include <memory>
#include "infraestructura/FuentesDeTexto.h"
#include "puertos/IFuenteDeTexto.h"

class RegistroDeFuentesDeTexto {
public:
    static RegistroDeFuentesDeTexto &instancia() {
        static RegistroDeFuentesDeTexto registro;
        return registro;
    }
    void registrar(std::shared_ptr<IFuenteDeTexto> fuente) {
        fuentes_[fuente->nombre()] = std::move(fuente);
    }
    std::shared_ptr<IFuenteDeTexto> obtener(const QString &nombre) const {
        return fuentes_.value(nombre);
    }
    QStringList nombres() const { return fuentes_.keys(); }

private:
    RegistroDeFuentesDeTexto() {
        registrar(std::make_shared<FuenteSubtitulosYouTube>());
        registrar(std::make_shared<FuenteWhisper>("base"));
    }
    QMap<QString, std::shared_ptr<IFuenteDeTexto>> fuentes_;
};
