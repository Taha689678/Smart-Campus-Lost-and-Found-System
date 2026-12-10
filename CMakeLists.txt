cmake_minimum_required(VERSION 3.21)

project(SmartCampusLostAndFound VERSION 1.0.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)
set(CMAKE_AUTOUIC ON)

# Allow passing -DCMAKE_PREFIX_PATH="D:/Qt/6.8.3/msvc2022_64"
find_package(Qt6 REQUIRED COMPONENTS Core Gui Widgets Svg)

set(CORE_SOURCES
    src/storage/CsvStorage.cpp
    src/services/SmartMatcher.cpp
    src/services/CampusService.cpp
)

set(UI_SOURCES
    src/main.cpp
    src/ui/TreeVisualizerWidget.cpp
    src/ui/Dialogs.cpp
    src/ui/DsaLabWidget.cpp
    src/ui/MainWindow.cpp
)

set(HEADERS
    src/models/Item.h
    src/models/Claim.h
    src/models/ActionRecord.h
    src/models/MatchResult.h
    src/dsa/DynamicArray.h
    src/dsa/LinkedList.h
    src/dsa/Stack.h
    src/dsa/Queue.h
    src/dsa/TreeVisualNode.h
    src/dsa/BST.h
    src/dsa/AVLTree.h
    src/dsa/Searching.h
    src/dsa/Sorting.h
    src/storage/CsvStorage.h
    src/services/SmartMatcher.h
    src/services/CampusService.h
    src/ui/IconHelper.h
    src/ui/TreeVisualizerWidget.h
    src/ui/Dialogs.h
    src/ui/DsaLabWidget.h
    src/ui/MainWindow.h
)

qt_add_executable(SmartCampusLostAndFound WIN32
    ${CORE_SOURCES}
    ${UI_SOURCES}
    ${HEADERS}
    resources/resources.qrc
)

target_include_directories(SmartCampusLostAndFound PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/src)
target_link_libraries(SmartCampusLostAndFound PRIVATE Qt6::Core Qt6::Gui Qt6::Widgets Qt6::Svg)

# Standalone C++17 Automated Test Suite for DSA, Services, Smart Matching, and CSV Storage
add_executable(SmartCampusTests
    ${CORE_SOURCES}
    tests/TestSuite.cpp
)
target_include_directories(SmartCampusTests PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/src)

if(MSVC)
    target_compile_options(SmartCampusLostAndFound PRIVATE /W4 /utf-8)
    target_compile_options(SmartCampusTests PRIVATE /W4 /utf-8)
else()
    target_compile_options(SmartCampusLostAndFound PRIVATE -Wall -Wextra)
    target_compile_options(SmartCampusTests PRIVATE -Wall -Wextra)
endif()

# Copy initial sample data folder next to executable if not already present
add_custom_command(TARGET SmartCampusLostAndFound POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E make_directory "$<TARGET_FILE_DIR:SmartCampusLostAndFound>/data"
    COMMAND ${CMAKE_COMMAND} -E copy_directory "${CMAKE_CURRENT_SOURCE_DIR}/data" "$<TARGET_FILE_DIR:SmartCampusLostAndFound>/data"
)
