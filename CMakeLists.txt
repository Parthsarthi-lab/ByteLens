cmake_minimum_required(VERSION 3.21)
project(ByteLens VERSION 0.1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_AUTOMOC ON)

find_package(Qt6 REQUIRED COMPONENTS Widgets)
include(CTest)

add_library(bytelens_core STATIC
    src/Byte.h
    src/ByteConverter.h src/ByteConverter.cpp
    src/InputValidator.h src/InputValidator.cpp
    src/ByteModel.h src/ByteModel.cpp
    src/FileHandler.h src/FileHandler.cpp
    src/EditorController.h src/EditorController.cpp
)
target_include_directories(bytelens_core PUBLIC src)
target_link_libraries(bytelens_core PUBLIC Qt6::Core)

add_library(bytelens_ui STATIC src/MainWindow.h src/MainWindow.cpp)
target_link_libraries(bytelens_ui PUBLIC bytelens_core Qt6::Widgets)

qt_add_executable(ByteLens WIN32 src/main.cpp)
target_link_libraries(ByteLens PRIVATE bytelens_ui)

if(BUILD_TESTING)
    find_package(Qt6 REQUIRED COMPONENTS Test)
    add_executable(editor_tests tests/EditorTests.cpp)
    target_link_libraries(editor_tests PRIVATE bytelens_core Qt6::Test)
    add_test(NAME editor COMMAND editor_tests)

    add_executable(window_tests tests/WindowTests.cpp)
    target_link_libraries(window_tests PRIVATE bytelens_ui Qt6::Test)
    add_test(NAME window COMMAND window_tests -platform offscreen)
    set_tests_properties(editor window PROPERTIES TIMEOUT 30)
endif()


