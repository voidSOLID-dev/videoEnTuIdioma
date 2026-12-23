cmake_minimum_required(VERSION 3.20)
project(videoEnTuIdioma LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)

# GUI QML estilo kiosko: Quick + Qml. Widgets ya no se usa; la logica vive
# en aplicacion/ y la vista QML es tonta (MVVM).
find_package(Qt6 REQUIRED COMPONENTS Core Gui Qml Quick)

file(GLOB_RECURSE FUENTES CONFIGURE_DEPENDS src/*.cpp src/*.h)
set_source_files_properties(
    src/presentacion/VistaModeloDoblaje.h
    PROPERTIES SKIP_AUTOMOC ON)
qt_wrap_cpp(MOC_GENERADOS
    src/presentacion/VistaModeloDoblaje.h)
add_executable(videoEnTuIdioma ${FUENTES} ${MOC_GENERADOS} recursos.qrc)
target_include_directories(videoEnTuIdioma PRIVATE src)
target_link_libraries(videoEnTuIdioma PRIVATE Qt6::Core Qt6::Gui Qt6::Qml Qt6::Quick)
