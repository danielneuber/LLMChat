cmake_minimum_required(VERSION 3.21)
project(llm-hmi-chat LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)
set(CMAKE_PREFIX_PATH "~/Qt/6.11.0/macos")

set(CMAKE_AUTOUIC ON)
set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)

# Qt6
find_package(Qt6 REQUIRED COMPONENTS Core Quick)
qt_standard_project_setup()

# 1. Korrekte Variable nutzen und Pfad auflösen
get_filename_component(LLAMA_ABS_PATH "${CMAKE_CURRENT_SOURCE_DIR}/../llama.cpp" REALPATH)

# llama.cpp -- Pfad zum Build-Verzeichnis
set(LLAMA_CPP_DIR
    "${LLAMA_ABS_PATH}"
    CACHE PATH "Pfad zum llama.cpp-Quellverzeichnis"
)

set(LLAMA_BUILD_DIR
    "${LLAMA_CPP_DIR}/build"
    CACHE PATH "Pfad zum llama.cpp-Build-Verzeichnis"
)

set(SOURCES
    src/main.cpp
    src/LlmEngine.cpp
    src/LlmWorker.cpp
)

set(HEADERS
    include/EmbeddingStore.hpp
    include/LlmEngine.hpp
    include/LlmWorker.hpp
)

add_executable(${PROJECT_NAME}
    ${SOURCES}
    ${HEADERS}
    qml.qrc
)

qt_add_qml_module(${PROJECT_NAME}
    URI LlmHMIChat
    VERSION 1.0
    QML_FILES
        qml/Main.qml
        qml/ChatView.qml
        qml/AutocompleteField.qml
)

target_include_directories(${PROJECT_NAME} PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}/include
    ${LLAMA_CPP_DIR}/include
    ${LLAMA_CPP_DIR}/ggml/include
    ${LLAMA_CPP_DIR}/common
)

# Bibliotheken linken (statisch)
target_link_libraries(${PROJECT_NAME} PRIVATE
    ${LLAMA_BUILD_DIR}/src/libllama.a
    ${LLAMA_BUILD_DIR}/ggml/src/libggml.a
    ${LLAMA_BUILD_DIR}/ggml/src/libggml-base.a
    ${LLAMA_BUILD_DIR}/ggml/src/libggml-cpu.a
    ${LLAMA_BUILD_DIR}/ggml/src/ggml-blas/libggml-blas.a
    ${LLAMA_BUILD_DIR}/ggml/src/ggml-metal/libggml-metal.a
    ${LLAMA_BUILD_DIR}/common/libcommon.a

    Qt6::Core
    Qt6::Quick

    # macOS Spezifisch: Notwendig für Metal-Support auf dem M4
    "-framework Foundation"
    "-framework Accelerate"
    "-framework Metal"
    "-framework MetalKit"

    pthread
    dl
    m
)
