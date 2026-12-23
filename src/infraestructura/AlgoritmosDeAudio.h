#pragma once
// Adaptadores concretos del puerto IAlgoritmoDeAudio, en orden de
// recomendacion. Agregar uno nuevo: clase aqui + registro en aplicacion/.
#include "puertos/IAlgoritmoDeAudio.h"

// Conferencia: una sola persona hablando. Hay pausas entre frases, asi que
// cada frase puede extenderse en el silencio siguiente sin encimarse con
// nadie. Solo se re-sintetiza, con ritmo nativo, la frase que ni usando su
// pausa cabe. Resultado: casi toda la voz intacta y natural.
// El video espera a la voz: la voz nunca se apura. Cada frase que se sale
// empuja a las siguientes, y el video se estira en sus marcas de tiempo
// sin recodificar. Voz intacta, sin encimes, costo casi cero.
class AlgoritmoVideoEspera : public IAlgoritmoDeAudio {
public:
    QString nombre() const override { return "video-espera"; }
    QString descripcion() const override {
        return "El video espera a la voz: voz intacta, video estirado";
    }
    QString filtroDeRitmo(double) const override { return ""; }
};

class AlgoritmoConferencia : public IAlgoritmoDeAudio {
public:
    QString nombre() const override { return "conferencia"; }
    QString descripcion() const override {
        return "Conferencia: una voz, usa las pausas entre frases";
    }
    QString filtroDeRitmo(double) const override { return ""; }
};

class AlgoritmoResintesis : public IAlgoritmoDeAudio {
public:
    QString nombre() const override { return "resintesis"; }
    QString descripcion() const override {
        return "Re-sintesis con ritmo nativo de la voz (recomendado)";
    }
    QString filtroDeRitmo(double) const override { return ""; }
};

class AlgoritmoRubberband : public IAlgoritmoDeAudio {
public:
    QString nombre() const override { return "rubberband"; }
    QString descripcion() const override {
        return "Rubberband: estira el audio con alta calidad";
    }
    QString filtroDeRitmo(double factor) const override {
        return QString("rubberband=tempo=%1,").arg(factor, 0, 'f', 3);
    }
};

class AlgoritmoAtempo : public IAlgoritmoDeAudio {
public:
    QString nombre() const override { return "atempo"; }
    QString descripcion() const override {
        return "Atempo por frase: simple, ritmo irregular";
    }
    QString filtroDeRitmo(double factor) const override {
        return QString("atempo=%1,").arg(factor, 0, 'f', 3);
    }
};

class AlgoritmoSinAjuste : public IAlgoritmoDeAudio {
public:
    QString nombre() const override { return "sin-ajuste"; }
    QString descripcion() const override {
        return "Sin ajuste por frase: voz intacta, encime leve posible";
    }
    QString filtroDeRitmo(double) const override { return ""; }
};
