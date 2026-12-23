#pragma once
// ============================================================================
// videoEnTuIdioma - Doblaje HD
// ============================================================================
// Que hace:
//   Descarga un video de YouTube, transcribe su audio con Whisper, traduce
//   cada segmento al espanol, sintetiza la voz mexicana elegida (Jorge o
//   Dalia) y mezcla el doblaje en los tiempos originales del video.
//
// Arquitectura (grita su proposito, al estilo de Robert C. Martin):
//   src/dominio/         Perfil y Segmento: datos sin Qt ni herramientas.
//   src/puertos/         APIs (interfaces) de lo que el flujo necesita.
//   src/aplicacion/      Registro de plugins y coordinacion.
//   src/infraestructura/ Adaptadores: yt-dlp, Whisper, translate-shell,
//                        edge-tts y FFmpeg como procesos externos.
//   src/presentacion/    La ventana; solo presenta y delega.
// Principios SOLID aplicados:
//   - Responsabilidad unica: cada carpeta y cada etapa hacen una cosa.
//   - Abierto/cerrado: fuentes de texto nuevas entran como plugins por
//     IFuenteDeTexto y RegistroDeFuentesDeTexto, sin tocar el orquestador.
//   - Inversion de dependencias: el flujo depende de la API del puerto,
//     no de la herramienta concreta.
// Recompilar cuesta menos porque cambiar una etapa o un adaptador solo
// recompila su archivo, no todo el programa.
//
// Decisiones de diseno principales:
//   1. La aplicacion es C++/Qt 6 y orquesta herramientas externas
//      (yt-dlp, FFmpeg, whisper-cli, translate-shell y edge-tts) en vez de
//      enlazar bibliotecas pesadas. Cada herramienta hace una sola cosa y
//      puede actualizarse o sustituirse sin recompilar esta aplicacion.
//   2. Whisper corre como proceso externo (whisper.cpp), no como biblioteca
//      de Python. La version anterior fallo por incompatibilidad entre
//      bibliotecas de Python (metadata_errors en torchaudio), no por falta
//      de recursos; esta ruta elimina esa clase de fallo.
//   3. Hay dos perfiles de calidad porque el mismo programa debe correr en
//      una Dell modesta y en una workstation: el perfil declara resolucion,
//      modelo, hilos y beam, y el resto del flujo no cambia.
//   4. La traduccion usa translate-shell en linea y no Argos Translate
//      local, porque Argos arrastra PyTorch (varios GB) y choco con el
//      limite del /tmp en RAM de la Dell. El costo es necesitar internet,
//      que el flujo ya necesita para descargar el video y para edge-tts.
//   5. Todo proceso externo corre de forma asincrona con QProcess y
//      continuaciones (callbacks), para que la ventana nunca se congele
//      mientras una etapa tarda minutos.
//   6. Cada trabajo vive en su propia carpeta con estado guardado
//      (estado.json) y puntos de control por etapa: si se cancela o se
//      cierra la aplicacion, el menu "Retomar trabajo" continua donde
//      quedo, sin repetir descarga, transcripcion ni segmentos ya hechos.
//   7. El perfil Bajo usa los subtitulos de YouTube y el Alto Whisper:
//      en la Dell transcribir es lo caro; en la workstation sobra potencia
//      y Whisper da tiempos uniformes aunque no haya subtitulos.
//   8. La voz no se acelera por segmento hasta sonar apresurada: se calcula
//      un factor uniforme para todo el audio y el usuario reproduce el
//      video al porcentaje inverso, recuperando la voz natural y legible
//      sin recodificar el video, que seria lo caro en la Dell.
//   9. Cada etapa valida su salida antes de pasar a la siguiente (por
//      ejemplo, el WAV no puede estar vacio), para fallar en la etapa
//      correcta con un mensaje claro y no arrastrar el error.
// ============================================================================

#include <QDateTime>
#include <QMap>
#include <QObject>
#include <QStringList>
#include <QVariantList>
#include <QVector>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QProcess>
#include <QRegularExpression>
#include <QStandardPaths>
#include <QTimer>
#include <algorithm>
#include <memory>
#include <functional>
#include "dominio/Perfil.h"
#include "dominio/Segmento.h"
#include "aplicacion/RegistroDeFuentesDeTexto.h"
#include "aplicacion/RegistroDeAlgoritmosDeAudio.h"



// ============================================================================
// aplicacion/ControladorDeDoblaje.h -- caso de uso "doblar un video"
// ----------------------------------------------------------------------------
// Antes esta logica vivia en la ventana (VentanaPrincipal, Widgets). En la
// conversion QML se extrajo a la capa de aplicacion: es un QObject sin
// ningun widget, con estado plano y senales. La vista QML es tonta y el
// ViewModel (presentacion/VistaModeloDoblaje.h) traduce este estado a
// propiedades Q_PROPERTY. Honestidad: el flujo sigue siendo una clase
// orquestadora grande; el siguiente paso DDD seria partirla en casos de
// uso por etapa detras de puertos (ITraductor, ISintetizador...).
// ============================================================================
class ControladorDeDoblaje : public QObject {
public:
    explicit ControladorDeDoblaje(QObject *parent = nullptr) : QObject(parent) {
        carpetaSalida = QDir::homePath() + "/Videos nuevos";
        QDir().mkpath(carpetaSalida);
        nombresPerfiles = {"Conferencia (una voz, 480p, velocidad 100%)",
                           "Bajo - Dell (480p, subtitulos de YouTube)",
                           "Alto - Workstation (maxima calidad, Whisper large-v3)"};
        datosPerfiles = {"", "", ""};
        cargarPerfilesPersonalizados();
        cargarPerfilEnControles();
    }

    // --- Estado de entrada (lo escribe el ViewModel) ---
    QString url;
    QString carpetaSalida;
    int indicePerfil = 0;
    bool vozMasculina = true;
    // Configuracion vigente editable (sale del perfil, se puede ajustar):
    bool usaSubtitulos = true;
    QString modeloWhisper = "base";
    int altura = 480;
    int hilos = 2;
    int beam = 1;
    int velocidad = 100;
    QString algoritmoDeAudio = "video-espera";
    QString formatoSalida = "mkv";  // "mkv" o "mp4"
    bool soloVoz = true;  // predeterminado en Conferencia: solo la voz doblada

    // --- Estado observable (lo lee el ViewModel) ---
    QStringList nombresPerfiles;
    QStringList datosPerfiles;  // JSON compacto por perfil guardado, "" en presets
    QString infoPerfil;
    QString infoTitulo = "Titulo: -";
    QString infoDatos = "Datos: -";
    QString registro;
    int progreso = 0;
    bool ocupado = false;
    bool puedeReproducir = false;
    QString ultimoVideoFinal;
    QString validacionSalida;  // resumen ffprobe del ultimo video entregado

    QStringList descripcionesAlgoritmos() const {
        QStringList lista;
        for (const auto &a : RegistroDeAlgoritmosDeAudio::instancia().todos())
            lista << a->descripcion();
        return lista;
    }
    QStringList nombresAlgoritmos() const {
        QStringList lista;
        for (const auto &a : RegistroDeAlgoritmosDeAudio::instancia().todos())
            lista << a->nombre();
        return lista;
    }

    void seleccionarPerfil(int indice) {
        indicePerfil = qBound(0, indice, nombresPerfiles.size() - 1);
        cargarPerfilEnControles();
    }
    void iniciar() { startPipeline(); }
    void cancelar() { cancelPipeline(); }
    void reproducir() { reproducirEnSMPlayer(); }
    void guardarPerfil(const QString &nombre) { guardarPerfilPersonalizado(nombre); }

    // Trabajos retomables: etiqueta visible + ruta, para el selector QML.
    QVariantList trabajosDisponibles() {
        QVariantList lista;
        const QString jobsDir = carpetaSalida.trimmed() + "/trabajos";
        const QStringList dirs = QDir(jobsDir).entryList(QDir::Dirs | QDir::NoDotAndDotDot,
                                                         QDir::Name | QDir::Reversed);
        for (const QString &dir : dirs) {
            QString label = dir;
            QFile file(jobsDir + "/" + dir + "/estado.json");
            if (file.open(QIODevice::ReadOnly | QIODevice::Text)) {
                const QJsonObject state = QJsonDocument::fromJson(file.readAll()).object();
                label += " | " + state["etapa"].toString() + " | " +
                         state["perfil"].toString() + " | " + state["url"].toString();
            }
            QVariantMap item;
            item["etiqueta"] = label;
            item["ruta"] = jobsDir + "/" + dir;
            lista << item;
        }
        return lista;
    }
    void retomarTrabajo(const QString &ruta) { resumeJob(ruta); }

public:
    // Avisos al ViewModel sin Q_OBJECT: la implementacion vive en el
    // encabezado y moc no generaba las senales; callbacks explicitos.
    std::function<void()> alCambiarEstado;
    std::function<void()> alCambiarRegistro;
    std::function<void(const QString &, const QString &, bool)> alMensaje;
private:
    void estadoCambiado() { if (alCambiarEstado) alCambiarEstado(); }
    void registroCambiado() { if (alCambiarRegistro) alCambiarRegistro(); }
    void mensaje(const QString &t, const QString &x, bool e) { if (alMensaje) alMensaje(t, x, e); }

private:
    bool cancelled = false;
    int translateAttempts = 0;
    QProcess *process = nullptr;

    QString workDir;
    QString videoFile;
    QString audioFile;
    QString transcriptBase;
    QVector<Segmento> segmentos;
    int indiceDeSegmento = 0;
    QStringList parcialesDeMezcla;
    int indiceParcial = 0;
    qint64 finDeLaFraseAnteriorMs = 0;
    Perfil perfilActivo;
    QString videoTitle;
    QString videoTitleEs;
    qint64 videoDurationSec = 0;
    double globalTempo = 1.0;
    int playbackPercent = 100;
    int translateDone = 0;
    QMap<QString, QDateTime> proveedorBloqueadoHasta;
    QVector<QProcess*> activeProcesses;

    // Valores de cada perfil y por que:
    // - Bajo: 480p porque descargar y mezclar video grande castiga disco y
    //   CPU de la Dell; modelo base porque large-v3 seria lentisimo ahi;
    //   2 hilos para no saturar la maquina; beam 1 porque es lo mas rapido.
    // - Alto: mejor formato disponible, large-v3 por precision, 8 hilos y
    //   beam 5 porque en la workstation sobra potencia.
    Perfil presetPerfil(int index) const {
        return index == 0 ? perfilConferencia() : index == 1 ? perfilBajoDell() : perfilAltoWorkstation();
    }

    // La configuracion vigente sale de los controles, no solo del perfil
    // elegido: asi el usuario puede ajustar opciones sin guardar perfil.

    Perfil perfilSeleccionado() const {
        Perfil p;
        p.nombre = nombresPerfiles.value(indicePerfil);
        p.usaSubtitulos = usaSubtitulos;
        p.modeloWhisper = modeloWhisper;
        p.archivoDelModelo = "ggml-" + p.modeloWhisper + ".bin";
        p.altura = altura;
        p.hilos = hilos;
        p.beam = beam;
        p.velocidadDeReproduccion = velocidad;
        p.algoritmoDeAudio = algoritmoDeAudio;
        p.formatoSalida = formatoSalida;
        p.soloVoz = soloVoz;
        p.formatoDeDescarga = p.altura > 0
            ? QString("bv*[height<=%1]+ba/b[height<=%1]/b").arg(p.altura)
            : "bv*+ba/b";
        return p;
    }

    void cargarPerfilEnControles() {
        Perfil p;
        const QString data = datosPerfiles.value(indicePerfil);
        if (!data.isEmpty()) {
            const QJsonObject o = QJsonDocument::fromJson(data.toUtf8()).object();
            p = {o["nombre"].toString(), "", o["modelo"].toString(),
                 "ggml-" + o["modelo"].toString() + ".bin", o["hilos"].toInt(2),
                 o["beam"].toInt(1), o["subtitulos"].toBool(), o["altura"].toInt(), o["velocidad"].toInt(100), o["algoritmo"].toString("resintesis"),
                 o["formatoSalida"].toString("mkv"), o["soloVoz"].toBool(true)};
        } else {
            p = presetPerfil(indicePerfil);
        }
        usaSubtitulos = p.usaSubtitulos;
        modeloWhisper = p.modeloWhisper;
        altura = p.altura;
        hilos = p.hilos;
        beam = p.beam;
        velocidad = p.velocidadDeReproduccion;
        algoritmoDeAudio = p.algoritmoDeAudio;
        formatoSalida = p.formatoSalida;
        soloVoz = p.soloVoz;
        actualizarInfoDelPerfil();
        estadoCambiado();
    }

    QString customPerfilsPath() const {
        return QDir::homePath() + "/.config/video-en-tu-idioma/perfiles.json";
    }

    void cargarPerfilesPersonalizados() {
        QFile file(customPerfilsPath());
        if (file.open(QIODevice::ReadOnly | QIODevice::Text)) {
            const QJsonArray array = QJsonDocument::fromJson(file.readAll()).array();
            for (const QJsonValue &value : array) {
                const QJsonObject o = value.toObject();
                nombresPerfiles << o["nombre"].toString();
                datosPerfiles << QString::fromUtf8(QJsonDocument(o).toJson(QJsonDocument::Compact));
            }
        }
    }

    void guardarPerfilPersonalizado(const QString &nombreCrudo) {
        const QString name = nombreCrudo.trimmed();
        if (name.isEmpty()) return;
        const Perfil p = perfilSeleccionado();
        QJsonObject o;
        o["nombre"] = name; o["subtitulos"] = p.usaSubtitulos; o["modelo"] = p.modeloWhisper;
        o["altura"] = p.altura; o["hilos"] = p.hilos; o["beam"] = p.beam; o["velocidad"] = p.velocidadDeReproduccion; o["algoritmo"] = p.algoritmoDeAudio;
        o["formatoSalida"] = p.formatoSalida; o["soloVoz"] = p.soloVoz;
        QJsonArray array;
        QFile file(customPerfilsPath());
        if (file.open(QIODevice::ReadOnly | QIODevice::Text))
            array = QJsonDocument::fromJson(file.readAll()).array();
        array.append(o);
        QDir().mkpath(QFileInfo(customPerfilsPath()).absolutePath());
        QFile out(customPerfilsPath());
        if (out.open(QIODevice::WriteOnly | QIODevice::Text))
            out.write(QJsonDocument(array).toJson(QJsonDocument::Indented));
        nombresPerfiles << name;
        datosPerfiles << QString::fromUtf8(QJsonDocument(o).toJson(QJsonDocument::Compact));
        indicePerfil = nombresPerfiles.size() - 1;
        appendLog("Perfil guardado: " + name);
        estadoCambiado();
    }

    // Etiquetas de procedencia por etapa. Cada archivo lleva en su nombre el
    // proceso y la configuracion de la que proviene; retomar no pregunta:
    // con la configuracion vigente se sabe que archivos son compatibles
    // (se reusan) y cuales faltan o difieren (se rehacen con nombre nuevo,
    // sin borrar el trabajo anterior).
    QString downloadTag() const {
        return perfilActivo.altura > 0 ? QString("h%1").arg(perfilActivo.altura) : "hmax";
    }
    QString textTag() const {
        return perfilActivo.usaSubtitulos ? "subtitulos" : "whisper-" + perfilActivo.modeloWhisper;
    }
    QString voiceTag() const { return vozMasculina ? "jorge" : "dalia"; }
    // La agrupacion en frases cambia los indices: traducciones y audios
    // llevan la etiqueta "-frases" para no reusar archivos de la version
    // que traducia fragmentos sueltos (indices incompatibles).
    QString frasesTag() const { return textTag() + "-frases"; }
    QString segmentFileName(int index) const {
        return QString("%1/segmento-%2-%3-%4.mp3").arg(workDir, frasesTag(), voiceTag())
                   .arg(index, 5, 10, QChar('0'));
    }
    QString mixedFile() const {
        return QString("%1/doblado-%2-%3.wav").arg(workDir, textTag(), voiceTag());
    }

    void actualizarInfoDelPerfil() {
        const Perfil p = perfilSeleccionado();
        infoPerfil = (
            p.usaSubtitulos
                ? QString("Formato: %1 | Texto: subtitulos de YouTube, espanol primero (Whisper base si no hay)").arg(p.formatoDeDescarga)
                : QString("Formato: %1 | Modelo Whisper: %2 | Hilos: %3 | Beam: %4")
                      .arg(p.formatoDeDescarga, p.modeloWhisper).arg(p.hilos).arg(p.beam));
    }

    void appendLog(const QString &text) {
        // Sin codigos de color ANSI: en el panel se ven como basura [1m[33m.
        QString limpio = text;
        limpio.remove(QRegularExpression(R"(\x1B\[[0-9;]*m)"));
        if (!registro.isEmpty()) registro += "<br>";
        registro += limpio.toHtmlEscaped();
        registroCambiado();
    }

    void fijarProgreso(int valor) {
        progreso = qBound(0, valor, 100);
        estadoCambiado();
    }

    void setBusy(bool busy) {
        ocupado = busy;
        estadoCambiado();
    }

    bool requireTool(const QString &tool) {
        if (!QStandardPaths::findExecutable(tool).isEmpty()) return true;
        mensaje("Falta una herramienta",
                     QString("No se encontro '%1' en el PATH. Revisa el README de instalacion.").arg(tool), true);
        return false;
    }

    QString modelPath() const {
        return QDir::homePath() + "/.local/share/video-en-tu-idioma/models/" + perfilActivo.archivoDelModelo;
    }

    // Punto de entrada del doblaje. Primero valida entradas y herramientas:
    // es mejor decir "falta edge-tts" al inicio que descubrirlo a mitad de
    // un proceso de minutos. El trabajo temporal va en una carpeta oculta
    // dentro de la carpeta de salida, para que el usuario vea donde queda
    // todo y pueda borrarla; se limpia al empezar cada doblaje.
    void startPipeline() {
        const QString enlace = this->url.trimmed();
        const QString outputDir = carpetaSalida.trimmed();
        if (enlace.isEmpty() || outputDir.isEmpty()) {
            mensaje("Datos incompletos", "Escribe el enlace y la carpeta de salida.", false);
            return;
        }
        for (const QString &tool : {"yt-dlp", "ffmpeg", "ffprobe", "whisper-cli", "edge-tts", "trans", "curl"}) {
            if (!requireTool(tool)) return;
        }
        QDir().mkpath(outputDir);
        perfilActivo = perfilSeleccionado();
        // Cada trabajo tiene su propia carpeta, con fecha y hora, dentro de
        // "trabajos". Nada se borra al empezar: lo descargado y transcrito
        // es trabajo ya pagado en tiempo, y debe poder retomarse.
        workDir = outputDir + "/trabajos/" +
                  QDateTime::currentDateTime().toString("yyyyMMdd-HHmmss");
        QDir().mkpath(workDir);
        audioFile = workDir + "/audio.wav";
        transcriptBase = workDir + "/transcript-" + textTag();
        cancelled = false;
        segmentos.clear();
        indiceDeSegmento = 0;
        registro.clear(); registroCambiado();
        fijarProgreso(0);
        setBusy(true);
        appendLog("Perfil: " + perfilActivo.nombre);
        appendLog("Carpeta del trabajo: " + workDir);
        saveState("iniciado");
        fetchMetadata();
    }


    // Titulo y duracion antes de descargar: el titulo traducido nombra el
    // archivo final y se muestra sobre la barra de progreso.
    void fetchMetadata() {
        runWithInput("yt-dlp",
                     {"--no-playlist", "--print", "%(title)s", "--print", "%(duration)s",
                      url.trimmed()},
                     {}, true,
                     [this](bool ok, const QByteArray &output) {
                         const QStringList lines = QString::fromUtf8(output).trimmed().split('\n');
                         if (ok && lines.size() >= 2) {
                             videoTitle = lines.at(0).trimmed();
                             videoDurationSec = lines.at(1).trimmed().toLongLong();
                         }
                         if (videoTitle.isEmpty()) videoTitle = "video";
                         updateInfoLabels();
                         runWithInput("trans", {"-b", "en:es"}, videoTitle.toUtf8(), true,
                                      [this](bool ok2, const QByteArray &out2) {
                                          videoTitleEs = ok2 ? QString::fromUtf8(out2).trimmed() : videoTitle;
                                          if (videoTitleEs.isEmpty()) videoTitleEs = videoTitle;
                                          updateInfoLabels();
                                          saveState("iniciado");
                                          if (perfilActivo.usaSubtitulos) downloadVideo();
                                          else ensureModel();
                                      });
                     });
    }

    QString formatDuration(qint64 seconds) const {
        if (seconds <= 0) return "-";
        const qint64 h = seconds / 3600, m = (seconds % 3600) / 60, sec = seconds % 60;
        return h > 0 ? QString("%1:%2:%3").arg(h).arg(m, 2, 10, QChar('0')).arg(sec, 2, 10, QChar('0'))
                     : QString("%1:%2").arg(m).arg(sec, 2, 10, QChar('0'));
    }

    QString formatSize(qint64 bytes) const {
        if (bytes <= 0) return "-";
        if (bytes >= qint64(1024) * 1024 * 1024)
            return QString::number(bytes / (1024.0 * 1024 * 1024), 'f', 2) + " GB";
        return QString::number(bytes / (1024.0 * 1024), 'f', 1) + " MB";
    }

    // Decisiones que afectan la calidad final, documentadas en la GUI sobre
    // la barra de progreso y guardadas junto al video final en un .txt con
    // el mismo nombre: quien vea el video sabra como se hizo.
    QString decisionesDeCalidad() const {
        const Perfil &p = perfilActivo;
        return QString(
            "Titulo: %1\n"
            "Enlace: %2\n"
            "Perfil: %3\n"
            "Fuente del texto: %4\n"
            "Altura del video: %5\n"
            "Voz: %6\n"
            "Frases (segmentos agrupados): %7\n"
            "Audio acelerado x%8; reproducir al %9% para voz natural\n"
            "Algoritmo de audio: %10\n"
            "Formato de salida: %11\n"
            "Audio: %12\n"
            "Validacion de salida: %13\n"
            "Fecha: %14\n")
            .arg(videoTitleEs, url.trimmed(), p.nombre,
                 p.usaSubtitulos ? "Subtitulos de YouTube (espanol primero)"
                                 : "Whisper " + p.modeloWhisper + ", hilos " +
                                       QString::number(p.hilos) + ", beam " + QString::number(p.beam),
                 p.altura > 0 ? QString::number(p.altura) + "p" : "maxima",
                 vozMasculina ? "Jorge (es-MX)" : "Dalia (es-MX)")
            .arg(segmentos.size())
            .arg(globalTempo, 0, 'f', 2).arg(playbackPercent)
            .arg(p.algoritmoDeAudio)
            .arg(p.formatoSalida.toUpper())
            .arg(p.soloVoz ? "solo voz, sin audio original"
                           : "voz con audio original atenuado de fondo")
            .arg(validacionSalida.isEmpty() ? "pendiente" : validacionSalida)
            .arg(QDateTime::currentDateTime().toString("yyyy-MM-dd HH:mm"));
    }

    void updateInfoLabels() {
        // (infoTitulo/infoDatos se asignan abajo; se notifica al final)
        infoTitulo = ("Titulo: " + (videoTitleEs.isEmpty() ? videoTitle : videoTitleEs));
        const qint64 size = videoFile.isEmpty() ? 0 : QFileInfo(videoFile).size();
        infoDatos = (QString("Datos: tamano %1 | duracion %2 | reproducir al %3%\n%4")
                              .arg(formatSize(size), formatDuration(videoDurationSec))
                              .arg(playbackPercent)
                              .arg(decisionesDeCalidad()));
        estadoCambiado();
    }

    QString safeFileName(const QString &title) const {
        QString name = title;
        name.replace(QRegularExpression(R"([\\/:*?"<>|])"), " ");
        name.replace(QRegularExpression(R"(\s+)"), " ");
        name = name.trimmed().left(120).trimmed();
        return name.isEmpty() ? "video doblado" : name;
    }

    // El modelo Whisper se descarga una sola vez y queda en
    // ~/.local/share/video-en-tu-idioma/models/. Se descarga a un archivo
    // .part y se renombra al final: si la descarga se corta, no queda un
    // modelo truncado que parezca valido. El tamano minimo distingue un
    // modelo real de un archivo vacio o una pagina de error.
    void ensureModel() {
        saveState("descargando-modelo");
        const QString path = modelPath();
        if (QFileInfo::exists(path) && QFileInfo(path).size() > 1024 * 1024) {
            downloadVideo();
            return;
        }
        QDir().mkpath(QFileInfo(path).absolutePath());
        fijarProgreso(5);
        appendLog("Descargando modelo Whisper " + perfilActivo.modeloWhisper + " (solo la primera vez)...");
        const QString url = "https://huggingface.co/ggerganov/whisper.cpp/resolve/main/" + perfilActivo.archivoDelModelo;
        run("curl", {"-L", "--fail", "-o", path + ".part", url}, [this, path](bool ok) {
            if (!ok) return fail("No se pudo descargar el modelo Whisper.");
            QFile::rename(path + ".part", path);
            downloadVideo();
        });
    }

    // yt-dlp descarga segun el formato del perfil y fusiona a MKV, porque
    // MKV acepta casi cualquier combinacion de video y audio sin recodificar.
    void downloadVideo() {
        saveState("descargando-video");
        fijarProgreso(15);
        appendLog("Descargando video con el perfil elegido...");
        QStringList args{"--no-playlist", "-f", perfilActivo.formatoDeDescarga,
                         "--merge-output-format", "mkv"};
        if (perfilActivo.usaSubtitulos) {
            // Subtitulos primero en espanol, manuales o traducidos por
            // YouTube, y si no en ingles; manuales si existen y automaticos
            // si no, convertidos a SRT para usar el mismo lector que Whisper.
            // Si vienen en espanol, la etapa de traduccion se ahorra entera.
            // --ignore-errors: si YouTube limita los subtitulos (HTTP 429),
            // el video se descarga igual y se sigue con lo que haya.
            // --sleep-subtitles espacia las peticiones para no provocar el limite.
            args << "--write-subs" << "--write-auto-subs" << "--sub-langs" << "es.*,es,en.*,en"
                 << "--sub-format" << "srt/vtt/best" << "--convert-subs" << "srt"
                 << "--ignore-errors" << "--sleep-subtitles" << "3";
        }
        args << "-o" << workDir + "/video-" + downloadTag() + ".%(ext)s" << url.trimmed();
        run("yt-dlp", args,
            [this](bool ok) {
                Q_UNUSED(ok);  // con --ignore-errors manda el archivo, no el codigo
                if (!findVideoFile() || QFileInfo(videoFile).size() == 0)
                    return fail("yt-dlp no pudo descargar el video.");
                // Solo extensiones de video: con subtitulos, "video.*" tambien
                // atrapa video.es.srt y FFmpeg recibiria un SRT como video.
                updateInfoLabels();
                if (QFileInfo::exists(transcriptBase + ".srt") &&
                    parseSrt(transcriptBase + ".srt")) {
                    agruparEnFrases();
                    loadTranslations();
                    appendLog("Texto compatible reusado; no se repite esa etapa.");
                    indiceDeSegmento = 0;
                    translateNext();
                    return;
                }
                if (perfilActivo.usaSubtitulos && loadSubtitles()) {
                    indiceDeSegmento = 0;
                    translateNext();
                    return;
                }
                if (perfilActivo.usaSubtitulos)
                    appendLog("Sin subtitulos utilizables; se usa Whisper base como respaldo.");
                extractAudio();
            });
    }


    // Busca el SRT de subtitulos descargado junto al video. Los subtitulos
    // automaticos repiten lineas en cascada; se descartan duplicados
    // consecutivos para no doblar la misma frase varias veces.

    // Los subtitulos de YouTube anotan sonidos que no son dialogo:
    // [Applause], [Music], [Aplausos], [Musica], risas, etc. Si se doblan,
    // la voz anuncia "aplausos" encima de los aplausos reales y se encima
    // con la musica. Esos segmentos se tratan como silencio.
    bool esAnotacionSonora(const QString &texto) const {
        const QString t = texto.trimmed().toLower();
        if (t.startsWith('[') && t.endsWith(']')) return true;
        if (t.startsWith('(') && t.endsWith(')')) return true;
        static const QStringList sonidos = {
            "applause", "aplausos", "music", "musica", "música", "laughter",
            "risas", "cheering", "ovacion", "ovación", "silence", "silencio",
            "blank_audio", "inaudible", "crosstalk", "background music"};
        for (const QString &sonido : sonidos)
            if (t == sonido || t == "[" + sonido + "]" || t == "(" + sonido + ")") return true;
        return false;
    }

    QString quitarAnotacionesSonoras(QString texto) const {
        texto.remove(QRegularExpression(R"(\[[^\]]*\])"));
        texto.remove(QRegularExpression(R"(\([^)]*\))"));
        return texto.replace(QRegularExpression(R"(\s+)"), " ").trimmed();
    }

    bool loadSubtitles() {
        const QStringList subs = QDir(workDir).entryList({"video-" + downloadTag() + "*.srt"}, QDir::Files);
        if (subs.isEmpty()) return false;
        // Preferir espanol: video.es.srt, video.es-419.srt, etc.
        QString chosen = subs.first();
        bool spanish = false;
        for (const QString &sub : subs) {
            if (sub.contains(".es.") || sub.contains(".es-")) { chosen = sub; spanish = true; break; }
        }
        segmentos.clear();
        if (!parseSrt(workDir + "/" + chosen)) return false;
        QVector<Segmento> clean;
        for (Segmento &seg : segmentos) {
            seg.textoOriginal.remove(QRegularExpression(R"(<[^>]*>)"));
            if (esAnotacionSonora(seg.textoOriginal)) continue;
            seg.textoOriginal = quitarAnotacionesSonoras(seg.textoOriginal);
            if (seg.textoOriginal.isEmpty()) continue;
            if (!clean.isEmpty() && clean.last().textoOriginal == seg.textoOriginal) {
                clean.last().finMs = seg.finMs;
                continue;
            }
            clean.push_back(seg);
        }
        segmentos = clean;
        agruparEnFrases();
        if (segmentos.isEmpty()) return false;
        appendLog(QString("Subtitulos de YouTube en %1: %2 segmentos.")
                      .arg(spanish ? "espanol" : "ingles").arg(segmentos.size()));
        if (spanish) {
            // Ya vienen traducidos: el texto es su propia traduccion y la
            // etapa de traduccion se salta sola al verlos llenos.
            for (Segmento &seg : segmentos) seg.textoTraducido = seg.textoOriginal;
            saveTranslations();
            appendLog("Subtitulos en espanol: se ahorra la etapa de traduccion.");
        }
        // Se guardan como transcript.srt para que retomar use el mismo camino.
        QFile::remove(transcriptBase + ".srt");
        QFile::copy(workDir + "/" + chosen, transcriptBase + ".srt");
        return true;
    }

    // Whisper espera WAV mono de 16 kHz; FFmpeg hace esa conversion.
    void extractAudio() {
        saveState("extrayendo-audio");
        fijarProgreso(30);
        appendLog("Extrayendo audio WAV mono de 16 kHz...");
        run("ffmpeg", {"-hide_banner", "-loglevel", "error", "-y", "-i", videoFile, "-vn", "-ac", "1", "-ar", "16000", audioFile},
            [this](bool ok) {
                // Esta comprobacion evita el fallo de tu version anterior:
                // un WAV de 0 bytes no debe pasar a Whisper.
                if (!ok || !QFileInfo::exists(audioFile) || QFileInfo(audioFile).size() <= 44) {
                    return fail("La extraccion de audio fallo o produjo un WAV vacio.");
                }
                transcribe();
            });
    }

    // whisper-cli genera un SRT: texto con tiempos por segmento. Esos
    // tiempos son los que despues colocan cada frase doblada en su lugar.
    void transcribe() {
        saveState("transcribiendo");
        fijarProgreso(45);
        appendLog("Transcribiendo con Whisper " + perfilActivo.modeloWhisper + "...");
        run("whisper-cli",
            {"-m", modelPath(), "-f", audioFile, "-l", "auto", "-osrt", "-of", transcriptBase,
             "-t", QString::number(perfilActivo.hilos), "-bs", QString::number(perfilActivo.beam)},
            [this](bool ok) {
                if (!ok || !parseSrt(transcriptBase + ".srt") || segmentos.isEmpty()) {
                    return fail("Whisper no produjo una transcripcion utilizable.");
                }
                appendLog(QString("Segmentos detectados: %1").arg(segmentos.size()));
                agruparEnFrases();
                indiceDeSegmento = 0;
                translateNext();
            });
    }

    qint64 parseTime(const QString &value) const {
        const QRegularExpression re(R"((\d+):(\d+):(\d+),(\d+))");
        const auto match = re.match(value);
        if (!match.hasMatch()) return 0;
        return ((match.captured(1).toLongLong() * 60 + match.captured(2).toLongLong()) * 60 +
                match.captured(3).toLongLong()) * 1000 + match.captured(4).toLongLong();
    }

    // Lee el SRT a memoria. Se eligio SRT y no JSON porque es texto simple,
    // inspeccionable a ojo si algo sale mal, y suficiente para este flujo.
    bool parseSrt(const QString &path) {
        segmentos.clear();
        QFile file(path);
        if (!file.open(QIODevice::ReadOnly | QIODevice::Text)) return false;
        const QString content = QString::fromUtf8(file.readAll()).replace("\r\n", "\n");
        const QStringList blocks = content.split("\n\n", Qt::SkipEmptyParts);
        for (const QString &block : blocks) {
            const QStringList lines = block.split('\n', Qt::SkipEmptyParts);
            if (lines.size() < 3 || !lines.at(1).contains("-->")) continue;
            const QStringList times = lines.at(1).split("-->");
            Segmento segment;
            segment.inicioMs = parseTime(times.at(0).trimmed());
            segment.finMs = parseTime(times.at(1).trimmed());
            segment.textoOriginal = lines.mid(2).join(' ').trimmed();
            if (!segment.textoOriginal.isEmpty()) segmentos.push_back(segment);
        }
        return !segmentos.isEmpty();
    }

    // Agrupacion en frases completas (aprendido del doblaje real de una
    // conferencia de 2191 segmentos): los subtitulos cortan las oraciones
    // en fragmentos y traducir fragmentos da espanol torcido. Se unen
    // segmentos consecutivos hasta puntuacion final (. ? ! ...), pausa
    // larga (>1.5 s), longitud maxima (220 caracteres) o duracion maxima
    // (25 s). El segmento agrupado conserva el inicio del primero y el
    // fin del ultimo. Las anotaciones sonoras ([Applause], [Music]) no
    // se doblan: actuan como frontera y se descartan, dejando su hueco
    // de silencio en los tiempos. Aplica venga el texto de subtitulos o
    // de Whisper, siempre antes de traducir.
    void agruparEnFrases() {
        QVector<Segmento> frases;
        bool frontera = true;  // tras una anotacion sonora no se une a traves
        for (Segmento seg : segmentos) {
            seg.textoOriginal.remove(QRegularExpression(R"(<[^>]*>)"));
            if (esAnotacionSonora(seg.textoOriginal)) { frontera = true; continue; }
            seg.textoOriginal = quitarAnotacionesSonoras(seg.textoOriginal);
            if (seg.textoOriginal.isEmpty()) continue;
            bool unir = false;
            if (!frases.isEmpty() && !frontera) {
                const Segmento &prev = frases.last();
                const QString t = prev.textoOriginal.trimmed();
                const bool puntuacionFinal = t.endsWith('.') || t.endsWith('?') ||
                    t.endsWith('!') || t.endsWith(QChar(0x2026)) ||
                    t.endsWith("\"") || t.endsWith(')');
                const qint64 pausa = seg.inicioMs - prev.finMs;
                unir = !puntuacionFinal && pausa <= 1500 &&
                       prev.textoOriginal.size() + 1 + seg.textoOriginal.size() <= 220 &&
                       seg.finMs - prev.inicioMs <= 25000;
            }
            if (unir) {
                Segmento &prev = frases.last();
                prev.textoOriginal += " " + seg.textoOriginal;
                prev.textoOriginal.replace(QRegularExpression(R"(\s+([.,;:!?]))"), "\\1");
                prev.finMs = seg.finMs;
            } else {
                frases.push_back(seg);
            }
            frontera = false;
        }
        if (frases.size() != segmentos.size())
            appendLog(QString("Segmentos agrupados en frases completas: %1 -> %2.")
                          .arg(segmentos.size()).arg(frases.size()));
        segmentos = frases;
        // Refrescar el bloque de datos: sin esto mostraba "Segmentos: 0",
        // porque se pinto antes de conocer la transcripcion.
        updateInfoLabels();
    }

    // Traduccion en paralelo con 3 trabajadores: traducir es esperar red,
    // no CPU, asi que varios segmentos a la vez acortan la etapa sin
    // castigar la Dell. El limite de 3 y los reintentos con espera cuidan
    // no provocar el limite de peticiones del servicio. Cada traduccion se
    // guarda al llegar, para poder retomar a mitad.
    QString elegirMotorDeTraduccion() {
        // Diagnostico por proveedor: si un motor dio rate limiting, queda
        // en descanso 20 minutos y se usa el siguiente disponible.
        for (const QString &motor : {"google", "bing", "yandex", "mymemory"}) {
            if (QDateTime::currentDateTime() >= proveedorBloqueadoHasta.value(motor))
                return motor;
        }
        return "";  // todos en descanso
    }

    void registrarLimiteDeProveedor(const QString &motor) {
        proveedorBloqueadoHasta[motor] = QDateTime::currentDateTime().addSecs(20 * 60);
        appendLog(QString("Diagnostico: %1 nos limito (rate limiting). "
                          "Queda en descanso 20 minutos; se sigue con otro proveedor.")
                      .arg(motor));
    }

    QString extraerTraduccion(const QString &engine, const QByteArray &output) const {
        if (engine != "mymemory") return QString::fromUtf8(output).trimmed();
        const QJsonObject raiz = QJsonDocument::fromJson(output).object();
        return raiz["responseData"].toObject()["translatedText"].toString().trimmed();
    }

    bool esErrorDeTraduccion(const QString &texto) const { return esErrorDeProveedor(texto) || texto.contains("QUERY LENGTH LIMIT") || texto.contains("INVALID EMAIL") || texto.contains("MYMEMORY WARNING"); }

    void translateNext() {
        saveState("traduciendo");
        translateDone = 0;
        for (const Segmento &seg : segmentos) if (!seg.textoTraducido.isEmpty()) ++translateDone;
        indiceDeSegmento = 0;
        translateWorker();  // un solo trabajador: tres provocaban el limite de Google
    }

    void translateWorker() {
        if (cancelled) return;
        while (indiceDeSegmento < segmentos.size()) {
            const int index = indiceDeSegmento++;
            Segmento &segment = segmentos[index];
            if (esAnotacionSonora(segment.textoOriginal)) {
                segment.textoTraducido = " ";
                saveTranslations();
                if (++translateDone >= segmentos.size()) return finishTranslation();
                continue;
            }
            if (!segment.textoTraducido.isEmpty()) continue;
            fijarProgreso(55 + (15 * translateDone / qMax(1, segmentos.size())));
            const QString engine = elegirMotorDeTraduccion();
            if (engine.isEmpty()) {
                appendLog("Todos los proveedores en descanso; esperando 60 s...");
                QTimer::singleShot(60000, this, [this, index] { translateRetry(index); });
                return;
            }
            if (engine.isEmpty()) {
            appendLog("Todos los proveedores en descanso; esperando 60 s...");
            QTimer::singleShot(60000, this, [this, index] { translateRetry(index); });
            return;
        }
        runWithInput(engine == "mymemory" ? "curl" : "trans",
                         engine == "mymemory"
                             ? QStringList{"-s", "-G", "https://api.mymemory.translated.net/get",
                                           "--data-urlencode", "q=" + segment.textoOriginal,
                                           "--data-urlencode", "langpair=en|es"}
                             : QStringList{"-b", "-e", engine, "en:es"},
                         segment.textoOriginal.toUtf8(), true,
                         [this, index, engine](bool ok, const QByteArray &output) {
                             Segmento &seg = segmentos[index];
                             if (!ok || esErrorDeTraduccion(QString::fromUtf8(output))) {
                             if (esErrorDeTraduccion(QString::fromUtf8(output)))
                                 registrarLimiteDeProveedor(engine);
                                 if (esErrorDeTraduccion(QString::fromUtf8(output)))
                                     registrarLimiteDeProveedor(engine);
                                 if (++seg.intentosDeTraduccion <= 8 && !cancelled) {
                                     appendLog(QString("Traduccion fallida; reintento %1 en %2 s...")
                                                   .arg(seg.intentosDeTraduccion).arg(seg.intentosDeTraduccion * 15));
                                     QTimer::singleShot(seg.intentosDeTraduccion * 15000, this, [this, index] {
                                         indiceDeSegmento = qMin(indiceDeSegmento, index);
                                         // Reasignar este segmento: se marca pendiente
                                         // y un trabajador lo retoma.
                                         segmentos[index].textoTraducido.clear();
                                         translateRetry(index);
                                     });
                                     return;
                                 }
                                 return fail("translate-shell fallo tras varios reintentos. "
                                             "El trabajo quedo guardado; retomalo en unos minutos.");
                             }
                             seg.textoTraducido = extraerTraduccion(engine, output);
                             if (seg.textoTraducido.isEmpty()) seg.textoTraducido = seg.textoOriginal;
                             appendLog(seg.textoTraducido);
                         registro += QString("<br><span style=\"color:#9fb4c8;font-size:15px\">\u21b3 proveedor: %1</span>").arg(engine);
                         registroCambiado();
                             saveTranslations();
                             if (++translateDone >= segmentos.size()) return finishTranslation();
                             QTimer::singleShot(700, this, [this] { translateWorker(); });
                         });
            return;
        }
        if (translateDone >= segmentos.size()) finishTranslation();
    }

    void translateRetry(int index) {
        if (cancelled) return;
        Segmento &segment = segmentos[index];
        const QString engine = elegirMotorDeTraduccion();
        if (engine.isEmpty()) {
            appendLog("Todos los proveedores en descanso; esperando 60 s...");
            QTimer::singleShot(60000, this, [this, index] { translateRetry(index); });
            return;
        }
        runWithInput(engine == "mymemory" ? "curl" : "trans",
                         engine == "mymemory"
                             ? QStringList{"-s", "-G", "https://api.mymemory.translated.net/get",
                                           "--data-urlencode", "q=" + segment.textoOriginal,
                                           "--data-urlencode", "langpair=en|es"}
                             : QStringList{"-b", "-e", engine, "en:es"},
                         segment.textoOriginal.toUtf8(), true,
                     [this, index, engine](bool ok, const QByteArray &output) {
                         Segmento &seg = segmentos[index];
                         if (!ok || esErrorDeTraduccion(QString::fromUtf8(output))) {
                             if (esErrorDeTraduccion(QString::fromUtf8(output)))
                                 registrarLimiteDeProveedor(engine);
                             if (++seg.intentosDeTraduccion <= 8 && !cancelled) {
                                 QTimer::singleShot(seg.intentosDeTraduccion * 15000, this,
                                                    [this, index] { translateRetry(index); });
                                 return;
                             }
                             return fail("translate-shell fallo tras varios reintentos. "
                                         "El trabajo quedo guardado; retomalo en unos minutos.");
                         }
                         seg.textoTraducido = extraerTraduccion(engine, output);
                         if (seg.textoTraducido.isEmpty()) seg.textoTraducido = seg.textoOriginal;
                         appendLog(seg.textoTraducido);
                         registro += QString("<br><span style=\"color:#9fb4c8;font-size:15px\">\u21b3 proveedor: %1</span>").arg(engine);
                         registroCambiado();
                         saveTranslations();
                         if (++translateDone >= segmentos.size()) return finishTranslation();
                         translateWorker();
                     });
    }

    void finishTranslation() {
        indiceDeSegmento = 0;
        synthesizeNext();
    }

    QString voiceName() const {
        return vozMasculina ? "es-MX-JorgeNeural" : "es-MX-DaliaNeural";
    }

    // Sintetiza un MP3 por segmento con la voz elegida. Un archivo por
    // segmento, y no uno solo continuo, porque cada frase debe colocarse
    // en su tiempo original al mezclar.

    // edge-tts devuelve NoAudioReceived cuando el texto trae caracteres que
    // la voz no puede pronunciar (codigo, simbolos, URLs). Se limpia el
    // texto antes de sintetizar y, si aun asi falla, el segmento queda en
    // silencio en vez de tumbar todo el doblaje.
    QString limpiarTextoParaVoz(QString texto) const {
        texto.remove(QRegularExpression(R"(https?://\S+)"));
        texto.replace(QRegularExpression(R"([#*_`~<>{}\[\]\\|^])"), " ");
        texto.replace(QRegularExpression(R"(\s+)"), " ");
        return texto.trimmed();
    }

    void synthesizeNext() {
        if (indiceDeSegmento >= segmentos.size()) {
            indiceDeSegmento = 0;
            probeNext();
            return;
        }
        fijarProgreso(70 + (15 * indiceDeSegmento / qMax(1, segmentos.size())));
        Segmento &segment = segmentos[indiceDeSegmento];
        saveState("sintetizando-voz");
        segment.archivoDeAudio = segmentFileName(indiceDeSegmento);
        if (QFileInfo::exists(segment.archivoDeAudio) && QFileInfo(segment.archivoDeAudio).size() > 0) {
            ++indiceDeSegmento;  // segmento ya sintetizado en una corrida anterior
            synthesizeNext();
            return;
        }
        if (segment.textoTraducido.trimmed().isEmpty()) {
            // Segmentoo en silencio: se genera audio mudo de su duracion para
            // que la mezcla conserve los tiempos.
            const double seconds = qMax(0.1, (segment.finMs - segment.inicioMs) / 1000.0);
            run("ffmpeg", {"-hide_banner", "-loglevel", "error", "-y", "-f", "lavfi", "-i", "anullsrc=r=48000:cl=stereo",
                           "-t", QString::number(seconds), segment.archivoDeAudio},
                [this](bool ok) {
                    if (!ok) return fail("FFmpeg no pudo generar el segmento en silencio.");
                    ++indiceDeSegmento;
                    synthesizeNext();
                });
            return;
        }
        const QString textoLimpio = limpiarTextoParaVoz(segment.textoTraducido);
        if (textoLimpio.isEmpty()) {
            segment.textoTraducido = " ";
            synthesizeNext();
            return;
        }
        run("edge-tts",
            {"--voice", voiceName(), "--text", textoLimpio, "--write-media", segment.archivoDeAudio},
            [this, &segment](bool ok) {
                if (!ok || !QFileInfo::exists(segment.archivoDeAudio) ||
                    QFileInfo(segment.archivoDeAudio).size() == 0) {
                    appendLog("Segmento sin audio de voz; queda en silencio: " + segment.textoTraducido);
                    segment.textoTraducido = " ";
                    synthesizeNext();
                    return;
                }
                ++indiceDeSegmento;
                synthesizeNext();
            });
    }

    // Mezcla: cada segmento se retrasa (adelay) hasta su tiempo original
    // y todos se suman (amix). normalize=0 evita que FFmpeg baje el volumen
    // al sumar muchas pistas. Si la frase en espanol dura mas que su
    // segmento, se acelera con atempo justo lo necesario para que quepa,
    // con tope de 1.35: mas alla la voz suena apresurada y se prefiere un
    // encime leve antes que una voz ininteligible.

    // Mide la duracion real de cada segmento sintetizado. La frase en
    // espanol suele durar mas que la original en ingles; sin esta medida,
    // al mezclar en los tiempos originales los dialogos se enciman.
    void probeNext() {
        if (indiceDeSegmento >= segmentos.size()) {
            mixDubbedAudio();
            return;
        }
        Segmento &segment = segmentos[indiceDeSegmento];
        runWithInput("ffprobe",
                     {"-v", "error", "-show_entries", "format=duration",
                      "-of", "csv=p=0", segment.archivoDeAudio},
                     {}, true,
                     [this, &segment](bool ok, const QByteArray &output) {
                         segment.duracionDelAudioMs = ok ? qint64(QString::fromUtf8(output).trimmed().toDouble() * 1000) : 0;
                         if (segment.duracionDelAudioMs <= 0) {
                             // Archivo invalido o vacio: se reemplaza por
                             // silencio de su duracion, no tumba la mezcla.
                             appendLog("Segmento invalido; queda en silencio: " + segment.archivoDeAudio);
                             const double segundos = qMax(0.1, (segment.finMs - segment.inicioMs) / 1000.0);
                             run("ffmpeg", {"-hide_banner", "-loglevel", "error", "-y", "-f", "lavfi",
                                            "-i", "anullsrc=r=48000:cl=stereo", "-t",
                                            QString::number(segundos), segment.archivoDeAudio},
                                 [this](bool) { probeNext(); });
                             return;
                         }
                         // Re-sintesis: si la frase se sale de su ventana, la
                         // voz la dice de nuevo con ritmo nativo mas rapido,
                         // en vez de estirar el audio despues.
                         qint64 ventana = qMax<qint64>(1, segment.finMs - segment.inicioMs);
                         if (perfilActivo.algoritmoDeAudio == "conferencia" &&
                             indiceDeSegmento + 1 < segmentos.size())
                             ventana = qMax(ventana, segmentos[indiceDeSegmento + 1].inicioMs - segment.inicioMs);
                         const double factorGlobal = 100.0 / perfilActivo.velocidadDeReproduccion;
                         if ((perfilActivo.algoritmoDeAudio == "resintesis" || perfilActivo.algoritmoDeAudio == "conferencia") && !segment.resintetizado &&
                             segment.duracionDelAudioMs > ventana * factorGlobal * 1.02) {
                             segment.resintetizado = true;
                             const int porcentaje = qMin(50, int(100.0 * segment.duracionDelAudioMs /
                                                                  (ventana * factorGlobal) - 100.0 + 0.5));
                             appendLog(QString("Re-sintetizando frase con ritmo +%1%: %2")
                                           .arg(porcentaje).arg(segment.textoTraducido));
                             run("edge-tts",
                                 {"--voice", voiceName(), "--rate", QString("+%1%").arg(porcentaje),
                                  "--text", limpiarTextoParaVoz(segment.textoTraducido),
                                  "--write-media", segment.archivoDeAudio},
                                 [this](bool) { probeNext(); });
                             return;
                         }
                         ++indiceDeSegmento;
                         probeNext();
                     });
    }

    void mixDubbedAudio() {
        saveState("mezclando");
        playbackPercent = perfilActivo.velocidadDeReproduccion;
        globalTempo = 100.0 / playbackPercent;
        appendLog(QString("Velocidad del perfil %1%: audio acelerado x%2.")
                      .arg(playbackPercent).arg(globalTempo, 0, 'f', 3));
        updateInfoLabels();
        fijarProgreso(88);
        // Mezcla por lotes: un video largo tiene mas de mil segmentos y
        // FFmpeg no puede abrir mil entradas a la vez. Cada lote de 60 se
        // mezcla a un WAV parcial sin perdida, y los parciales se mezclan
        // con el video en la pasada final, codificando AAC una sola vez.
        parcialesDeMezcla.clear();
        finDeLaFraseAnteriorMs = 0;
        indiceParcial = 0;
        appendLog(QString("Mezclando %1 segmentos por lotes de 60...").arg(segmentos.size()));
        mezclarSiguienteLote();
    }

    void mezclarSiguienteLote() {
        const int inicio = indiceParcial * 60;
        if (inicio >= segmentos.size()) { mezclarParcialesConVideo(); return; }
        const int fin = qMin(segmentos.size(), inicio + 60);
        const QString parcial = workDir + QString("/mezcla-parcial-%1.wav").arg(indiceParcial);
        QStringList args{"-hide_banner", "-loglevel", "error", "-y"};
        for (int i = inicio; i < fin; ++i) args << "-i" << segmentos.at(i).archivoDeAudio;
        QStringList filters, labels;
        const auto algoritmo = RegistroDeAlgoritmosDeAudio::instancia().obtener(perfilActivo.algoritmoDeAudio);
        for (int i = inicio; i < fin; ++i) {
            const Segmento &seg = segmentos.at(i);
            qint64 ventana = qMax<qint64>(1, seg.finMs - seg.inicioMs);
            if (perfilActivo.algoritmoDeAudio == "conferencia" && i + 1 < segmentos.size())
                ventana = qMax(ventana, segmentos.at(i + 1).inicioMs - seg.inicioMs);
            double tempo = 1.0;
            if (seg.duracionDelAudioMs > ventana * globalTempo)
                tempo = qMin(1.35, double(seg.duracionDelAudioMs) / (ventana * globalTempo));
            const QString filtro = tempo > 1.02 ? algoritmo->filtroDeRitmo(tempo) : "";
            // El video espera a la voz: colocacion acumulada, cada frase
            // empieza cuando la anterior ya termino de decirse.
            qint64 colocacion = qint64(seg.inicioMs * globalTempo);
            if (perfilActivo.algoritmoDeAudio == "video-espera") {
                colocacion = qMax(colocacion, finDeLaFraseAnteriorMs);
                finDeLaFraseAnteriorMs = colocacion + seg.duracionDelAudioMs;
            }
            filters << QString("[%1:a]aresample=48000,%2adelay=%3:all=1[a%4]")
                           .arg(i - inicio).arg(filtro)
                           .arg(colocacion).arg(i);
            labels << QString("[a%1]").arg(i);
        }
        filters << QString("%1amix=inputs=%2:duration=longest:normalize=0[dub]")
                       .arg(labels.join("")).arg(fin - inicio);
        args << "-filter_complex" << filters.join(';') << "-map" << "[dub]"
             << "-ac" << "2" << "-ar" << "48000" << parcial;
        run("ffmpeg", args, [this, parcial](bool ok) {
            if (!ok) return fail("FFmpeg no pudo mezclar un lote de segmentos.");
            parcialesDeMezcla << parcial;
            ++indiceParcial;
            mezclarSiguienteLote();
        });
    }

    void mezclarParcialesConVideo() {
        const bool esMp4 = perfilActivo.formatoSalida == "mp4";
        const QString output = carpetaSalida.trimmed() + "/" + safeFileName(videoTitleEs) +
                               (esMp4 ? ".mp4" : ".mkv");
        QStringList args{"-hide_banner", "-loglevel", "error", "-y"};
        if (perfilActivo.algoritmoDeAudio == "video-espera" && videoDurationSec > 0 &&
            finDeLaFraseAnteriorMs > videoDurationSec * 1000) {
            const double escala = double(finDeLaFraseAnteriorMs) / (videoDurationSec * 1000.0);
            args << "-itsscale" << QString::number(escala, 'f', 4);
            appendLog(QString("El video espera a la voz: marcas de tiempo x%1.").arg(escala, 0, 'f', 3));
        }
        args << "-i" << videoFile;
        for (const QString &parcial : parcialesDeMezcla) args << "-i" << parcial;
        QStringList labels, filtros;
        for (int i = 0; i < parcialesDeMezcla.size(); ++i) labels << QString("[%1:a]").arg(i + 1);
        const QString filtroGlobal = globalTempo > 1.01
            ? QString(",atempo=%1").arg(globalTempo, 0, 'f', 3) : "";
        if (!perfilActivo.soloVoz) {
            // Audio original atenuado de fondo (12%): se escucha el ambiente
            // sin competir con la voz doblada. Con soloVoz, ni se mapea.
            filtros << QString("[0:a]aresample=48000,volume=0.12%1[orig]").arg(filtroGlobal);
            labels << "[orig]";
        }
        filtros << QString("%1amix=inputs=%2:duration=longest:normalize=0%3[dub]")
                       .arg(labels.join("")).arg(labels.size()).arg(filtroGlobal);
        args << "-filter_complex" << filtros.join(';')
             << "-map" << "0:v:0" << "-map" << "[dub]";
        if (esMp4) {
            // MP4: H.264+AAC con faststart, lo reproduce todo (celular,
            // Drive). Recodifica el video solo en este formato; veryfast
            // para no castigar la Dell, crf 23 calidad razonable.
            args << "-c:v" << "libx264" << "-preset" << "veryfast" << "-crf" << "23"
                 << "-pix_fmt" << "yuv420p" << "-movflags" << "+faststart";
        } else {
            args << "-c:v" << "copy";  // MKV: copia sin recodificar
        }
        args << "-c:a" << "aac" << "-b:a" << "192k"
             << "-ac" << "2" << "-ar" << "48000" << output;
        run("ffmpeg", args, [this, output](bool ok) {
            if (!ok) return fail("FFmpeg no pudo crear el video final.");
            finalizarDoblaje(output);
        });
    }

    // Union final: el video se copia sin recodificar (rapido y sin perdida)
    // y solo el audio doblado se codifica a AAC, que cualquier reproductor
    // entiende. El resultado es video_doblado.mkv en la carpeta elegida.
    // Validacion de salida antes de entregar (aprendido del doblaje real:
    // un MKV/AV1 valido se quedo "procesando" en Drive; hay que comprobar
    // el archivo, no suponerlo). ffprobe verifica que existan pista de
    // video y de audio, duraciones razonables y tamano > 0. El resumen va
    // al panel y al .txt de decisiones. Si falla: error claro, sin borrar
    // el trabajo ni el archivo, para poder retomar o inspeccionar.
    void finalizarDoblaje(const QString &output) {
        fijarProgreso(95);
        appendLog("Validando el video final con ffprobe...");
        runWithInput("ffprobe",
                     {"-v", "error", "-show_entries",
                      "stream=codec_type,codec_name,duration:format=duration,size",
                      "-of", "json", output},
                     {}, true,
                     [this, output](bool ok, const QByteArray &salida) {
                         const QJsonObject raiz = QJsonDocument::fromJson(salida).object();
                         double durVideo = 0, durAudio = 0;
                         QString codecVideo, codecAudio;
                         for (const QJsonValue &v : raiz["streams"].toArray()) {
                             const QJsonObject st = v.toObject();
                             if (st["codec_type"].toString() == "video") {
                                 durVideo = st["duration"].toString().toDouble();
                                 codecVideo = st["codec_name"].toString();
                             } else if (st["codec_type"].toString() == "audio") {
                                 durAudio = st["duration"].toString().toDouble();
                                 codecAudio = st["codec_name"].toString();
                             }
                         }
                         const QJsonObject formato = raiz["format"].toObject();
                         const double durTotal = formato["duration"].toString().toDouble();
                         const qint64 tamano = QFileInfo(output).size();
                         if (durVideo <= 0) durVideo = durTotal;
                         if (durAudio <= 0) durAudio = durTotal;
                         const double diferencia = qAbs(durVideo - durAudio);
                         const bool valido = ok && tamano > 0 && !codecVideo.isEmpty() &&
                             !codecAudio.isEmpty() && durVideo > 0 && durAudio > 0 &&
                             diferencia <= qMax(3.0, durVideo * 0.02);
                         validacionSalida = QString(
                             "%1, video %2 %3 s, audio %4 %5 s, diferencia %6 s, tamano %7")
                             .arg(valido ? "correcta" : "FALLO")
                             .arg(codecVideo).arg(durVideo, 0, 'f', 1)
                             .arg(codecAudio).arg(durAudio, 0, 'f', 1)
                             .arg(diferencia, 0, 'f', 1)
                             .arg(formatSize(tamano));
                         appendLog("Validacion de salida: " + validacionSalida);
                         if (!valido) {
                             saveState("validacion-fallida");
                             return fail("La validacion del video final fallo (" +
                                         validacionSalida + "). El trabajo y el archivo "
                                         "quedan guardados; retoma o inspecciona " + output);
                         }
                         saveState("terminado");
                         // Mismo nombre que el video final, extension .txt.
                         QFile notas(QFileInfo(output).absolutePath() + "/" +
                                     QFileInfo(output).completeBaseName() + ".txt");
                         if (notas.open(QIODevice::WriteOnly | QIODevice::Text))
                             notas.write(decisionesDeCalidad().toUtf8());
                         fijarProgreso(100);
                         appendLog("Listo: " + output);
                         ultimoVideoFinal = output;
                         puedeReproducir = true; estadoCambiado();
                         setBusy(false);
                         mensaje("Doblaje terminado",
                                 "Video guardado en:\n" + output +
                                 QString("\n\nReproducir al %1% para escuchar la voz natural.")
                                     .arg(playbackPercent), false);
                     });
    }

    // Abre el video final en SMPlayer a la velocidad del perfil. La accion
    // "set speed" no se aplico; las acciones reales de SMPlayer son
    // dec_speed_1, que baja 1% cada vez, repetida hasta el porcentaje.
    void reproducirEnSMPlayer() {
        if (ultimoVideoFinal.isEmpty() || !QFileInfo::exists(ultimoVideoFinal)) {
            mensaje("Sin video final",
                         "Todavia no hay un video doblado terminado en esta sesion.", false);
            return;
        }
        const int velocidad = perfilSeleccionado().velocidadDeReproduccion;
        QStringList acciones;
        for (int i = velocidad; i < 100; ++i) acciones << "dec_speed_1";
        QStringList argumentos;
        if (!acciones.isEmpty()) argumentos << "-actions" << acciones.join(" ");
        argumentos << "-fullscreen" << ultimoVideoFinal;
        const bool ok = QProcess::startDetached("smplayer", argumentos);
        if (!ok) mensaje("SMPlayer", "No se pudo iniciar SMPlayer.", false);
    }

    // Lanzador generico de procesos externos. MergedChannels junta salida
    // normal y errores en el registro, porque para diagnosticar importa
    // ver todo lo que la herramienta dijo, en orden.
    template <typename Callback>
    void run(const QString &program, const QStringList &args, Callback callback) {
        runWithInput(program, args, {}, false, [callback](bool ok, const QByteArray &) { callback(ok); });
    }

    template <typename Callback>
    void runWithInput(const QString &program, const QStringList &args, const QByteArray &input,
                      bool captureOnly, Callback callback) {
        auto *proc = new QProcess(this);
        process = proc;
        activeProcesses.push_back(proc);
        proc->setProcessChannelMode(QProcess::MergedChannels);
        auto captured = std::make_shared<QByteArray>();
        connect(proc, &QProcess::readyRead, this, [this, proc, captured, captureOnly] {
            const QByteArray data = proc->readAll();
            captured->append(data);
            const QString text = QString::fromUtf8(data);
            if (!captureOnly && !text.trimmed().isEmpty()) appendLog(text.trimmed());
        });
        connect(proc, qOverload<int, QProcess::ExitStatus>(&QProcess::finished), this,
                [this, proc, callback, captured](int exitCode, QProcess::ExitStatus status) {
                    captured->append(proc->readAll());
                    activeProcesses.removeAll(proc);
                    proc->deleteLater();
                    if (cancelled) return;
                    callback(status == QProcess::NormalExit && exitCode == 0, *captured);
                });
        connect(proc, &QProcess::errorOccurred, this, [this, program](QProcess::ProcessError) {
            appendLog("No se pudo iniciar: " + program);
        });
        proc->start(program, args);
        if (!input.isEmpty()) proc->write(input);
        proc->closeWriteChannel();
    }

    // Cancelar: se marca la bandera y se mata el proceso en curso. La
    // bandera evita que la etapa interrumpida se reporte como error:
    // cancelar es una decision del usuario, no un fallo.
    void cancelPipeline() {
        cancelled = true;
        appendLog("Cancelado por el usuario. El trabajo puede retomarse con el menu Retomar.");
        saveState("cancelado");
        for (QProcess *proc : activeProcesses) proc->kill();
        setBusy(false);
    }


    // Estado del trabajo en su carpeta. Se guarda en cada cambio de etapa
    // para que el menu de retomar sepa que es cada carpeta sin adivinar.
    void saveState(const QString &stage) {
        if (workDir.isEmpty()) return;
        QJsonObject state;
        state["url"] = url.trimmed();
        state["perfilIndice"] = indicePerfil;
        state["perfil"] = perfilActivo.nombre;
        state["voz"] = vozMasculina ? "Jorge" : "Dalia";
        state["carpetaSalida"] = carpetaSalida.trimmed();
        state["etapa"] = stage;
        state["titulo"] = videoTitle;
        state["tituloEs"] = videoTitleEs;
        state["duracionSeg"] = videoDurationSec;
        state["etiquetaDescarga"] = downloadTag();
        state["etiquetaTexto"] = textTag();
        state["etiquetaVoz"] = voiceTag();
        state["reproducirPorcentaje"] = playbackPercent;
        state["formatoSalida"] = perfilActivo.formatoSalida;
        state["soloVoz"] = perfilActivo.soloVoz;
        state["actualizado"] = QDateTime::currentDateTime().toString(Qt::ISODate);
        QFile file(workDir + "/estado.json");
        if (file.open(QIODevice::WriteOnly | QIODevice::Text)) {
            file.write(QJsonDocument(state).toJson(QJsonDocument::Indented));
        }
    }

    // Las traducciones se guardan despues de cada segmento: retomar a mitad
    // de la traduccion no repite las ya hechas.
    void saveTranslations() {
        QJsonArray array;
        for (const Segmento &segment : segmentos) array.append(segment.textoTraducido);
        QFile file(workDir + "/traducciones-" + frasesTag() + ".json");
        if (file.open(QIODevice::WriteOnly | QIODevice::Text)) {
            file.write(QJsonDocument(array).toJson());
        }
    }

    void loadTranslations() {
        QFile file(workDir + "/traducciones-" + frasesTag() + ".json");
        if (!file.open(QIODevice::ReadOnly | QIODevice::Text)) return;
        const QJsonArray array = QJsonDocument::fromJson(file.readAll()).array();
        int purgadas = 0;
        for (int i = 0; i < qMin(array.size(), segmentos.size()); ++i) {
            const QString texto = array.at(i).toString();
            if (esErrorDeTraduccion(texto)) {
                // Traduccion contaminada con el error del servicio: se
                // descarta y su audio se borra para re-sintetizarlo bien.
                segmentos[i].textoTraducido.clear();
                QFile::remove(segmentFileName(i));
                ++purgadas;
            } else {
                segmentos[i].textoTraducido = texto;
            }
        }
        if (purgadas > 0)
            appendLog(QString("Descartadas %1 traducciones contaminadas con errores del servicio.").arg(purgadas));
    }

    bool findVideoFile() {
        const QStringList files = QDir(workDir).entryList(
            {"video-" + downloadTag() + ".mkv", "video-" + downloadTag() + ".mp4",
             "video-" + downloadTag() + ".webm", "video-" + downloadTag() + ".mov",
             "video.mkv", "video.mp4", "video.webm", "video.mov"}, QDir::Files);
        if (files.isEmpty()) return false;
        videoFile = workDir + "/" + files.first();
        return true;
    }


    // Trabajos de versiones anteriores no llevan etiqueta: se renombran a la
    // etiqueta que les corresponde para poder reusarlos sin perderlos.
    void migrateLegacyFiles() {
        const auto move = [this](const QString &from, const QString &to) {
            if (QFileInfo::exists(workDir + "/" + from) && !QFileInfo::exists(workDir + "/" + to))
                QFile::rename(workDir + "/" + from, workDir + "/" + to);
        };
        move("transcript.srt", "transcript-" + textTag() + ".srt");
        move("traducciones.json", "traducciones-" + textTag() + ".json");
        move("doblado.wav", QFileInfo(mixedFile()).fileName());
        const QStringList old = QDir(workDir).entryList({"segment-*.mp3"}, QDir::Files);
        for (const QString &file : old) {
            const QString index = file.mid(8, 5);
            move(file, QFileInfo(segmentFileName(index.toInt())).fileName());
        }
    }

    // Menu para retomar: lista los trabajos de la carpeta de salida con su
    // etapa guardada, y continua desde el ultimo punto de control valido.
    // El punto de control se decide por los archivos que existen, no solo
    // por la etapa escrita: el archivo es la prueba de que la etapa termino.
    void resumeJob(const QString &ruta) {
        for (const QString &tool : {"yt-dlp", "ffmpeg", "ffprobe", "whisper-cli", "edge-tts", "trans", "curl"}) {
            if (!requireTool(tool)) return;
        }
        workDir = ruta;
        QFile file(workDir + "/estado.json");
        if (file.open(QIODevice::ReadOnly | QIODevice::Text)) {
            const QJsonObject state = QJsonDocument::fromJson(file.readAll()).object();
            url = state["url"].toString(); estadoCambiado();
            // Sin preguntas: manda la configuracion vigente de la GUI. Las
            // etiquetas deciden que archivos se reusan y cuales se rehacen.
            videoTitle = state["titulo"].toString();
            videoTitleEs = state["tituloEs"].toString();
            videoDurationSec = state["duracionSeg"].toVariant().toLongLong();
            playbackPercent = state["reproducirPorcentaje"].toInt(100);
        }
        perfilActivo = perfilSeleccionado();
        audioFile = workDir + "/audio.wav";
        transcriptBase = workDir + "/transcript-" + textTag();
        migrateLegacyFiles();
        segmentos.clear();
        indiceDeSegmento = 0;
        cancelled = false;
        registro.clear(); registroCambiado();
        setBusy(true);
        appendLog("Retomando trabajo: " + workDir);
        findVideoFile();
        updateInfoLabels();
        continueFromCheckpoint();
    }

    void continueFromCheckpoint() {
        const QString extensionFinal = perfilActivo.formatoSalida == "mp4" ? ".mp4" : ".mkv";
        if (QFileInfo::exists(carpetaSalida.trimmed() + "/" + safeFileName(videoTitleEs) + extensionFinal) &&
            !videoTitleEs.isEmpty()) {
            appendLog("Este trabajo ya esta terminado: " +
                      carpetaSalida.trimmed() + "/" + safeFileName(videoTitleEs) + extensionFinal);
            saveState("terminado");
            fijarProgreso(100);
            setBusy(false);
            return;
        }
        const bool haveVideo = findVideoFile() &&
            QFileInfo(videoFile).fileName().startsWith("video-" + downloadTag());
        if (!haveVideo && QFileInfo::exists(transcriptBase + ".srt")) {
            appendLog("La configuracion pide otra descarga; el texto compatible se reusa.");
            if (perfilActivo.usaSubtitulos) downloadVideo();
            else ensureModel();
            return;
        }
        if (QFileInfo::exists(transcriptBase + ".srt") && parseSrt(transcriptBase + ".srt")) {
            agruparEnFrases();
            loadTranslations();
            for (int i = 0; i < segmentos.size(); ++i) {
                segmentos[i].archivoDeAudio =
                    segmentFileName(i);
            }
            appendLog(QString("Transcripcion recuperada: %1 segmentos.").arg(segmentos.size()));
            updateInfoLabels();
            indiceDeSegmento = 0;
            translateNext();  // salta los ya traducidos y sintetizados
            return;
        }
        if (QFileInfo::exists(audioFile) && QFileInfo(audioFile).size() > 44) {
            appendLog("Audio recuperado; se transcribe sin volver a descargar.");
            transcribe();
            return;
        }
        if (haveVideo) {
            appendLog("Video recuperado; se extrae el audio sin volver a descargar.");
            extractAudio();
            return;
        }
        ensureModel();
    }

    void fail(const QString &message) {
        appendLog("ERROR: " + message);
        setBusy(false);
        mensaje("Error en el proceso", message, true);
    }
};

