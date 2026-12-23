#pragma once
// ============================================================================
// presentacion/VistaModeloDoblaje.h -- ViewModel (MVVM)
// ----------------------------------------------------------------------------
// Traduce el estado del ControladorDeDoblaje (aplicacion) a propiedades
// Q_PROPERTY que la vista QML enlaza, y los comandos de la vista a llamadas
// del controlador. La vista QML es tonta: no sabe de yt-dlp, Whisper ni
// proveedores; solo pinta roles del tema y reenvia clics.
// Tambien carga las plantillas de colores: tres de fabrica y las del
// usuario en ~/.config/video-en-tu-idioma/temas/*.json.
// ============================================================================
#include <QDir>
#include <QFile>
#include <QJsonDocument>
#include <QJsonObject>
#include <QObject>
#include <QStringList>
#include <QVariantList>
#include <QVariantMap>
#include "aplicacion/ControladorDeDoblaje.h"
#include "dominio/Tema.h"

class VistaModeloDoblaje : public QObject {
    Q_OBJECT
    Q_PROPERTY(QString url READ url WRITE fijarUrl NOTIFY estadoCambiado)
    Q_PROPERTY(QString carpetaSalida READ carpetaSalida WRITE fijarCarpetaSalida NOTIFY estadoCambiado)
    Q_PROPERTY(QStringList perfiles READ perfiles NOTIFY estadoCambiado)
    Q_PROPERTY(int indicePerfil READ indicePerfil WRITE seleccionarPerfil NOTIFY estadoCambiado)
    Q_PROPERTY(bool vozMasculina READ vozMasculina WRITE fijarVozMasculina NOTIFY estadoCambiado)
    Q_PROPERTY(bool usaSubtitulos READ usaSubtitulos WRITE fijarUsaSubtitulos NOTIFY estadoCambiado)
    Q_PROPERTY(QStringList modelos READ modelos CONSTANT)
    Q_PROPERTY(QString modeloWhisper READ modeloWhisper WRITE fijarModeloWhisper NOTIFY estadoCambiado)
    Q_PROPERTY(int altura READ altura WRITE fijarAltura NOTIFY estadoCambiado)
    Q_PROPERTY(int hilos READ hilos WRITE fijarHilos NOTIFY estadoCambiado)
    Q_PROPERTY(int beam READ beam WRITE fijarBeam NOTIFY estadoCambiado)
    Q_PROPERTY(int velocidad READ velocidad WRITE fijarVelocidad NOTIFY estadoCambiado)
    Q_PROPERTY(QStringList algoritmos READ algoritmos CONSTANT)
    Q_PROPERTY(int indiceAlgoritmo READ indiceAlgoritmo WRITE fijarIndiceAlgoritmo NOTIFY estadoCambiado)
    Q_PROPERTY(QString formatoSalida READ formatoSalida WRITE fijarFormatoSalida NOTIFY estadoCambiado)
    Q_PROPERTY(bool soloVoz READ soloVoz WRITE fijarSoloVoz NOTIFY estadoCambiado)
    Q_PROPERTY(QString infoPerfil READ infoPerfil NOTIFY estadoCambiado)
    Q_PROPERTY(QString infoTitulo READ infoTitulo NOTIFY estadoCambiado)
    Q_PROPERTY(QString infoDatos READ infoDatos NOTIFY estadoCambiado)
    Q_PROPERTY(QString registro READ registro NOTIFY registroCambiado)
    Q_PROPERTY(int progreso READ progreso NOTIFY estadoCambiado)
    Q_PROPERTY(bool ocupado READ ocupado NOTIFY estadoCambiado)
    Q_PROPERTY(bool puedeReproducir READ puedeReproducir NOTIFY estadoCambiado)
    Q_PROPERTY(QStringList temas READ temas NOTIFY temaCambiado)
    Q_PROPERTY(int indiceTema READ indiceTema WRITE seleccionarTema NOTIFY temaCambiado)
    Q_PROPERTY(QVariantMap tema READ tema NOTIFY temaCambiado)

public:
    explicit VistaModeloDoblaje(QObject *parent = nullptr)
        : QObject(parent), controlador_(new ControladorDeDoblaje(this)) {
        controlador_->alCambiarEstado = [this] { emit estadoCambiado(); };
        controlador_->alCambiarRegistro = [this] { emit registroCambiado(); };
        controlador_->alMensaje = [this](const QString &t, const QString &x, bool e) { emit mensaje(t, x, e); };
        cargarTemas();
    }

    QString url() const { return controlador_->url; }
    void fijarUrl(const QString &v) { controlador_->url = v; }
    QString carpetaSalida() const { return controlador_->carpetaSalida; }
    void fijarCarpetaSalida(const QString &v) { controlador_->carpetaSalida = v; emit estadoCambiado(); }
    QStringList perfiles() const { return controlador_->nombresPerfiles; }
    int indicePerfil() const { return controlador_->indicePerfil; }
    void seleccionarPerfil(int i) { controlador_->seleccionarPerfil(i); }
    bool vozMasculina() const { return controlador_->vozMasculina; }
    void fijarVozMasculina(bool v) { controlador_->vozMasculina = v; emit estadoCambiado(); }
    bool usaSubtitulos() const { return controlador_->usaSubtitulos; }
    void fijarUsaSubtitulos(bool v) { controlador_->usaSubtitulos = v; emit estadoCambiado(); }
    QStringList modelos() const { return {"base", "small", "medium", "large-v3"}; }
    QString modeloWhisper() const { return controlador_->modeloWhisper; }
    void fijarModeloWhisper(const QString &v) { controlador_->modeloWhisper = v; emit estadoCambiado(); }
    int altura() const { return controlador_->altura; }
    void fijarAltura(int v) { controlador_->altura = v; emit estadoCambiado(); }
    int hilos() const { return controlador_->hilos; }
    void fijarHilos(int v) { controlador_->hilos = v; emit estadoCambiado(); }
    int beam() const { return controlador_->beam; }
    void fijarBeam(int v) { controlador_->beam = v; emit estadoCambiado(); }
    int velocidad() const { return controlador_->velocidad; }
    void fijarVelocidad(int v) { controlador_->velocidad = v; emit estadoCambiado(); }
    QStringList algoritmos() const { return controlador_->descripcionesAlgoritmos(); }
    int indiceAlgoritmo() const {
        return qMax(0, controlador_->nombresAlgoritmos().indexOf(controlador_->algoritmoDeAudio));
    }
    void fijarIndiceAlgoritmo(int i) {
        controlador_->algoritmoDeAudio = controlador_->nombresAlgoritmos().value(i, "video-espera");
        emit estadoCambiado();
    }
    QString formatoSalida() const { return controlador_->formatoSalida; }
    void fijarFormatoSalida(const QString &v) { controlador_->formatoSalida = v; emit estadoCambiado(); }
    bool soloVoz() const { return controlador_->soloVoz; }
    void fijarSoloVoz(bool v) { controlador_->soloVoz = v; emit estadoCambiado(); }
    QString infoPerfil() const { return controlador_->infoPerfil; }
    QString infoTitulo() const { return controlador_->infoTitulo; }
    QString infoDatos() const { return controlador_->infoDatos; }
    QString registro() const { return controlador_->registro; }
    int progreso() const { return controlador_->progreso; }
    bool ocupado() const { return controlador_->ocupado; }
    bool puedeReproducir() const { return controlador_->puedeReproducir; }

    QStringList temas() const {
        QStringList lista;
        for (const Tema &t : temas_) lista << t.nombre;
        return lista;
    }
    int indiceTema() const { return indiceTema_; }
    void seleccionarTema(int i) {
        indiceTema_ = qBound(0, i, temas_.size() - 1);
        emit temaCambiado();
    }
    QVariantMap tema() const {
        const Tema &t = temas_.at(indiceTema_);
        return {{"fondo", t.fondo}, {"superficie", t.superficie},
                {"superficieSuave", t.superficieSuave}, {"texto", t.texto},
                {"textoSuave", t.textoSuave}, {"acento", t.acento},
                {"sobreAcento", t.sobreAcento}, {"exito", t.exito},
                {"aviso", t.aviso}, {"error", t.error}, {"borde", t.borde}};
    }

    Q_INVOKABLE void iniciar() { controlador_->iniciar(); }
    Q_INVOKABLE void cancelar() { controlador_->cancelar(); }
    Q_INVOKABLE void reproducir() { controlador_->reproducir(); }
    Q_INVOKABLE void guardarPerfil(const QString &nombre) { controlador_->guardarPerfil(nombre); }
    Q_INVOKABLE QVariantList trabajosDisponibles() { return controlador_->trabajosDisponibles(); }
    Q_INVOKABLE void retomarTrabajo(const QString &ruta) { controlador_->retomarTrabajo(ruta); }
    Q_INVOKABLE void recargarTemas() { cargarTemas(); emit temaCambiado(); }

signals:
    void estadoCambiado();
    void registroCambiado();
    void temaCambiado();
    void mensaje(const QString &titulo, const QString &texto, bool esError);

private:
    void cargarTemas() {
        temas_ = {temaPredeterminado(), temaClaroAltoContraste(), temaCineCalido()};
        // Plantillas del usuario: un JSON por plantilla con los roles.
        const QString dir = QDir::homePath() + "/.config/video-en-tu-idioma/temas";
        QDir().mkpath(dir);
        const QStringList archivos = QDir(dir).entryList({"*.json"}, QDir::Files, QDir::Name);
        for (const QString &archivo : archivos) {
            QFile file(dir + "/" + archivo);
            if (!file.open(QIODevice::ReadOnly | QIODevice::Text)) continue;
            const QJsonObject o = QJsonDocument::fromJson(file.readAll()).object();
            Tema t = temaPredeterminado();  // roles ausentes heredan la predeterminada
            t.nombre = o.value("nombre").toString(QFileInfo(archivo).completeBaseName());
            t.fondo = o.value("fondo").toString(t.fondo);
            t.superficie = o.value("superficie").toString(t.superficie);
            t.superficieSuave = o.value("superficieSuave").toString(t.superficieSuave);
            t.texto = o.value("texto").toString(t.texto);
            t.textoSuave = o.value("textoSuave").toString(t.textoSuave);
            t.acento = o.value("acento").toString(t.acento);
            t.sobreAcento = o.value("sobreAcento").toString(t.sobreAcento);
            t.exito = o.value("exito").toString(t.exito);
            t.aviso = o.value("aviso").toString(t.aviso);
            t.error = o.value("error").toString(t.error);
            t.borde = o.value("borde").toString(t.borde);
            temas_.push_back(t);
        }
        indiceTema_ = qBound(0, indiceTema_, temas_.size() - 1);
    }

    ControladorDeDoblaje *controlador_ = nullptr;
    QVector<Tema> temas_;
    int indiceTema_ = 0;
};
