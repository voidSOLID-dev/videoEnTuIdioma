#pragma once
// Registro de plugins de algoritmo de audio, en orden de recomendacion:
// el primero es el recomendado y el que la GUI selecciona por defecto.
#include <QVector>
#include <memory>
#include "infraestructura/AlgoritmosDeAudio.h"
#include "puertos/IAlgoritmoDeAudio.h"

class RegistroDeAlgoritmosDeAudio {
public:
    static RegistroDeAlgoritmosDeAudio &instancia() {
        static RegistroDeAlgoritmosDeAudio registro;
        return registro;
    }
    void registrar(std::shared_ptr<IAlgoritmoDeAudio> algoritmo) {
        algoritmos_.push_back(std::move(algoritmo));
    }
    const QVector<std::shared_ptr<IAlgoritmoDeAudio>> &todos() const { return algoritmos_; }
    std::shared_ptr<IAlgoritmoDeAudio> obtener(const QString &nombre) const {
        for (const auto &a : algoritmos_) if (a->nombre() == nombre) return a;
        return algoritmos_.first();
    }
private:
    RegistroDeAlgoritmosDeAudio() {
        registrar(std::make_shared<AlgoritmoVideoEspera>());
        registrar(std::make_shared<AlgoritmoConferencia>());
        registrar(std::make_shared<AlgoritmoResintesis>());
        registrar(std::make_shared<AlgoritmoRubberband>());
        registrar(std::make_shared<AlgoritmoAtempo>());
        registrar(std::make_shared<AlgoritmoSinAjuste>());
    }
    QVector<std::shared_ptr<IAlgoritmoDeAudio>> algoritmos_;
};
