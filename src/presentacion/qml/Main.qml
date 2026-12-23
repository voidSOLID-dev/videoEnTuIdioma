// ============================================================================
// Main.qml -- vista kiosko a pantalla completa (tonta, MVVM)
// Orden por flujo de trabajo: entrada (enlace/perfil/voz/salida) ->
// accion principal Iniciar -> progreso/registro -> resultado Reproducir.
// Cancelar y Retomar siempre visibles; ningun control desaparece.
// Solo conoce roles del tema (vm.tema) y propiedades del ViewModel (vm).
// ============================================================================
import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import QtQuick.Dialogs

ApplicationWindow {
    id: ventana
    visible: true
    visibility: Window.FullScreen
    title: "videoEnTuIdioma - Doblaje HD"
    color: vm.tema.fondo

    property var tema: vm.tema
    Connections {
        target: vm
        function onMensaje(titulo, texto, esError) {
            dialogoMensaje.title = titulo
            dialogoMensaje.text = texto
            dialogoMensaje.open()
        }
        function onRegistroCambiado() {
            registroArea.text = vm.registro
            registroArea.cursorPosition = registroArea.length
        }
    }

    component Etiqueta: Label {
        color: ventana.tema.texto
        font.pixelSize: 20
        wrapMode: Text.WordWrap
    }
    component BotonGrande: Button {
        font.pixelSize: 22
        implicitHeight: 64
        contentItem: Text {
            text: parent.text
            color: parent.enabled ? ventana.tema.sobreAcento : ventana.tema.textoSuave
            font: parent.font
            horizontalAlignment: Text.AlignHCenter
            verticalAlignment: Text.AlignVCenter
        }
        background: Rectangle {
            radius: 12
            color: parent.enabled ? ventana.tema.acento : ventana.tema.superficieSuave
            border.color: ventana.tema.borde
        }
    }
    component BotonSecundario: Button {
        font.pixelSize: 20
        implicitHeight: 56
        contentItem: Text {
            text: parent.text
            color: parent.enabled ? ventana.tema.texto : ventana.tema.textoSuave
            font: parent.font
            horizontalAlignment: Text.AlignHCenter
            verticalAlignment: Text.AlignVCenter
        }
        background: Rectangle {
            radius: 12
            color: ventana.tema.superficie
            border.color: ventana.tema.borde
            border.width: 2
        }
    }
    component Campo: TextField {
        font.pixelSize: 22
        implicitHeight: 56
        color: ventana.tema.texto
        placeholderTextColor: ventana.tema.textoSuave
        background: Rectangle {
            radius: 10
            color: ventana.tema.superficie
            border.color: ventana.tema.borde
            border.width: 2
        }
    }
    component Lista: ComboBox {
        font.pixelSize: 20
        implicitHeight: 56
        contentItem: Text {
            text: parent.displayText
            color: ventana.tema.texto
            font: parent.font
            verticalAlignment: Text.AlignVCenter
            leftPadding: 12
            elide: Text.ElideRight
        }
        background: Rectangle {
            radius: 10
            color: ventana.tema.superficie
            border.color: ventana.tema.borde
            border.width: 2
        }
    }
    component Numero: SpinBox {
        font.pixelSize: 20
        implicitHeight: 56
        editable: true
        contentItem: TextInput {
            text: parent.textFromValue(parent.value, parent.locale)
            color: ventana.tema.texto
            font: parent.font
            horizontalAlignment: Text.AlignHCenter
            verticalAlignment: Text.AlignVCenter
            readOnly: !parent.editable
            validator: parent.validator
        }
        background: Rectangle {
            radius: 10
            color: ventana.tema.superficie
            border.color: ventana.tema.borde
            border.width: 2
        }
    }

    RowLayout {
        anchors.fill: parent
        anchors.margins: 20
        spacing: 28

        // ---- Columna de entrada y acciones ----
        ScrollView {
            Layout.preferredWidth: 640
            Layout.fillHeight: true
            clip: true
            ColumnLayout {
            width: 620
            spacing: 10

            Etiqueta {
                text: "videoEnTuIdioma"
                font.pixelSize: 34
                font.bold: true
                color: ventana.tema.acento
            }
            Etiqueta { text: "1. Enlace del video de YouTube" }
            Campo {
                Layout.fillWidth: true
                placeholderText: "https://youtu.be/..."
                text: vm.url
                enabled: !vm.ocupado
                onTextEdited: vm.url = text
            }

            Etiqueta { text: "2. Perfil de calidad" }
            Lista {
                Layout.fillWidth: true
                model: vm.perfiles
                currentIndex: vm.indicePerfil
                enabled: !vm.ocupado
                onActivated: vm.indicePerfil = currentIndex
            }
            Etiqueta {
                text: vm.infoPerfil
                color: ventana.tema.textoSuave
                font.pixelSize: 17
                Layout.fillWidth: true
            }
            GridLayout {
                columns: 4
                columnSpacing: 12
                rowSpacing: 12
                Layout.fillWidth: true
                Etiqueta { text: "Texto" }
                Lista {
                    Layout.fillWidth: true
                    model: ["Subtitulos", "Whisper"]
                    currentIndex: vm.usaSubtitulos ? 0 : 1
                    enabled: !vm.ocupado
                    onActivated: vm.usaSubtitulos = currentIndex === 0
                }
                Etiqueta { text: "Modelo" }
                Lista {
                    Layout.fillWidth: true
                    model: vm.modelos
                    currentIndex: Math.max(0, vm.modelos.indexOf(vm.modeloWhisper))
                    enabled: !vm.ocupado
                    onActivated: vm.modeloWhisper = currentText
                }
                Etiqueta { text: "Altura" }
                Numero {
                    Layout.fillWidth: true
                    from: 0; to: 4320; stepSize: 120
                    value: vm.altura
                    enabled: !vm.ocupado
                    onValueModified: vm.altura = value
                }
                Etiqueta { text: "Velocidad %" }
                Numero {
                    Layout.fillWidth: true
                    from: 50; to: 100
                    value: vm.velocidad
                    enabled: !vm.ocupado
                    onValueModified: vm.velocidad = value
                }
                Etiqueta { text: "Hilos" }
                Numero {
                    Layout.fillWidth: true
                    from: 1; to: 64
                    value: vm.hilos
                    enabled: !vm.ocupado
                    onValueModified: vm.hilos = value
                }
                Etiqueta { text: "Beam" }
                Numero {
                    Layout.fillWidth: true
                    from: 1; to: 10
                    value: vm.beam
                    enabled: !vm.ocupado
                    onValueModified: vm.beam = value
                }
            }
            Etiqueta { text: "Algoritmo de audio" }
            Lista {
                Layout.fillWidth: true
                model: vm.algoritmos
                currentIndex: vm.indiceAlgoritmo
                enabled: !vm.ocupado
                onActivated: vm.indiceAlgoritmo = currentIndex
            }
            RowLayout {
                Layout.fillWidth: true
                spacing: 12
                Campo {
                    id: nombrePerfil
                    Layout.fillWidth: true
                    placeholderText: "Nombre para guardar esta configuracion"
                }
                BotonSecundario {
                    text: "Guardar perfil"
                    enabled: !vm.ocupado && nombrePerfil.text.trim().length > 0
                    onClicked: { vm.guardarPerfil(nombrePerfil.text); nombrePerfil.text = "" }
                }
            }

            Etiqueta { text: "3. Voz en espanol de Mexico" }
            RowLayout {
                spacing: 24
                RadioButton {
                    text: "Masculina (Jorge)"
                    font.pixelSize: 20
                    checked: vm.vozMasculina
                    enabled: !vm.ocupado
                    onClicked: vm.vozMasculina = true
                    contentItem: Text {
                        text: parent.text; color: ventana.tema.texto
                        font: parent.font; leftPadding: parent.indicator.width + 10
                        verticalAlignment: Text.AlignVCenter
                    }
                }
                RadioButton {
                    text: "Femenina (Dalia)"
                    font.pixelSize: 20
                    checked: !vm.vozMasculina
                    enabled: !vm.ocupado
                    onClicked: vm.vozMasculina = false
                    contentItem: Text {
                        text: parent.text; color: ventana.tema.texto
                        font: parent.font; leftPadding: parent.indicator.width + 10
                        verticalAlignment: Text.AlignVCenter
                    }
                }
            }

            Etiqueta { text: "4. Carpeta donde guardar el video doblado" }
            RowLayout {
                Layout.fillWidth: true
                spacing: 12
                Campo {
                    Layout.fillWidth: true
                    text: vm.carpetaSalida
                    enabled: !vm.ocupado
                    onTextEdited: vm.carpetaSalida = text
                }
                BotonSecundario {
                    text: "Cambiar..."
                    enabled: !vm.ocupado
                    onClicked: dialogoCarpeta.open()
                }
            }

            RowLayout {
                Layout.fillWidth: true
                spacing: 12
                Etiqueta { text: "Formato de salida" }
                Lista {
                    Layout.fillWidth: true
                    model: ["MKV", "MP4"]
                    currentIndex: vm.formatoSalida === "mp4" ? 1 : 0
                    enabled: !vm.ocupado
                    onActivated: vm.formatoSalida = currentIndex === 1 ? "mp4" : "mkv"
                }
            }
            CheckBox {
                text: "Solo voz (sin audio original)"
                font.pixelSize: 20
                checked: vm.soloVoz
                enabled: !vm.ocupado
                onClicked: vm.soloVoz = checked
                contentItem: Text {
                    text: parent.text; color: ventana.tema.texto
                    font: parent.font; leftPadding: parent.indicator.width + 10
                    verticalAlignment: Text.AlignVCenter
                }
            }

            Etiqueta { text: "Plantilla de colores" }
            Lista {
                Layout.fillWidth: true
                model: vm.temas
                currentIndex: vm.indiceTema
                onActivated: vm.indiceTema = currentIndex
            }

            Item { Layout.fillHeight: true }
            Etiqueta {
                text: vm.infoTitulo
                Layout.fillWidth: true
                font.pixelSize: 18
            }
            Etiqueta {
                text: vm.infoDatos
                Layout.fillWidth: true
                font.pixelSize: 17
                color: ventana.tema.textoSuave
            }
        }

        // ---- Columna de progreso, registro y resultado ----
        }
        ColumnLayout {
            Layout.fillWidth: true
            Layout.fillHeight: true
            spacing: 12

            Etiqueta { text: "Progreso y traduccion en vivo"; font.bold: true }
            Rectangle {
                Layout.fillWidth: true
                Layout.fillHeight: true
                radius: 14
                color: ventana.tema.superficie
                border.color: ventana.tema.borde
                border.width: 2
                ScrollView {
                    anchors.fill: parent
                    anchors.margins: 14
                    TextArea {
                        id: registroArea
                        readOnly: true
                        wrapMode: TextArea.Wrap
                        textFormat: TextEdit.RichText
                        font.pixelSize: 19
                        color: ventana.tema.texto
                        background: null
                    }
                }
            }
            ProgressBar {
                Layout.fillWidth: true
                implicitHeight: 36
                from: 0; to: 100
                value: vm.progreso
                contentItem: Item {
                    Rectangle {
                        width: parent.width * vm.progreso / 100
                        height: parent.height
                        radius: 10
                        color: ventana.tema.acento
                    }
                    Text {
                        anchors.centerIn: parent
                        text: vm.progreso + "%"
                        color: ventana.tema.texto
                        font.pixelSize: 20
                        font.bold: true
                    }
                }
                background: Rectangle {
                    radius: 10
                    color: ventana.tema.superficieSuave
                    border.color: ventana.tema.borde
                }
            }
            RowLayout {
                Layout.fillWidth: true
                spacing: 16
                BotonGrande {
                    text: "Iniciar"
                    Layout.preferredWidth: 200
                    enabled: !vm.ocupado
                    onClicked: vm.iniciar()
                }
                BotonSecundario {
                    text: "Cancelar"
                    Layout.preferredWidth: 220
                    enabled: vm.ocupado
                    onClicked: vm.cancelar()
                }
                BotonSecundario {
                    text: "Retomar..."
                    Layout.preferredWidth: 200
                    enabled: !vm.ocupado
                    onClicked: {
                        listaTrabajos.model = vm.trabajosDisponibles()
                        dialogoTrabajos.open()
                    }
                }
                BotonGrande {
                    text: "▶"
                    Layout.preferredWidth: 90
                    enabled: vm.puedeReproducir
                    onClicked: vm.reproducir()
                }
            }
        }
    }

    FolderDialog {
        id: dialogoCarpeta
        title: "Carpeta de salida"
        onAccepted: vm.carpetaSalida = selectedFolder.toString().replace("file://", "")
    }

    Dialog {
        id: dialogoTrabajos
        title: "Retomar trabajo"
        modal: true
        anchors.centerIn: parent
        width: Math.min(1000, ventana.width - 120)
        height: Math.min(640, ventana.height - 120)
        background: Rectangle { color: ventana.tema.superficie; radius: 14; border.color: ventana.tema.borde }
        ColumnLayout {
            anchors.fill: parent
            spacing: 14
            Etiqueta { text: "Elige el trabajo a retomar (se reusa todo lo compatible):" }
            ListView {
                id: listaTrabajos
                Layout.fillWidth: true
                Layout.fillHeight: true
                clip: true
                delegate: ItemDelegate {
                    width: listaTrabajos.width
                    text: modelData.etiqueta
                    font.pixelSize: 19
                    contentItem: Text {
                        text: parent.text; color: ventana.tema.texto
                        font: parent.font; elide: Text.ElideRight
                        verticalAlignment: Text.AlignVCenter
                    }
                    background: Rectangle { color: ventana.tema.superficieSuave; radius: 8 }
                    onClicked: {
                        dialogoTrabajos.close()
                        vm.retomarTrabajo(modelData.ruta)
                    }
                }
            }
            BotonSecundario {
                text: "Cerrar"
                Layout.alignment: Qt.AlignRight
                onClicked: dialogoTrabajos.close()
            }
        }
    }

    Dialog {
        id: dialogoMensaje
        modal: true
        anchors.centerIn: parent
        width: Math.min(760, ventana.width - 120)
        property alias text: textoMensaje.text
        background: Rectangle { color: ventana.tema.superficie; radius: 14; border.color: ventana.tema.borde }
        ColumnLayout {
            anchors.fill: parent
            spacing: 16
            Etiqueta { id: textoMensaje; Layout.fillWidth: true }
            BotonGrande {
                text: "Aceptar"
                Layout.alignment: Qt.AlignRight
                Layout.preferredWidth: 220
                onClicked: dialogoMensaje.close()
            }
        }
    }
}
