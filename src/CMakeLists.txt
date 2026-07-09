# Qt Application

# Qt automoc/uic/rcc settings
set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTOUIC ON)
set(CMAKE_AUTORCC ON)
set(CMAKE_INCLUDE_CURRENT_DIR ON)

# Include directories
include_directories(${CMAKE_CURRENT_SOURCE_DIR})
include_directories(${CMAKE_SOURCE_DIR}/algorithm)
include_directories(${CMAKE_SOURCE_DIR}/dynamicui)
include_directories(${CMAKE_SOURCE_DIR}/dynamicui/demo)

# Define the executable
add_executable(uavDemo
    main.cpp
    mainwindow.h
    mainwindow.cpp
    ${CMAKE_SOURCE_DIR}/dynamicui/demo/DynamicUIDemo.cpp
)

# Link Qt5 libraries and our library
target_link_libraries(uavDemo PRIVATE
    Qt5::Core
    Qt5::Gui
    Qt5::Widgets
    uavAlgorithm
    dynamicui
)

# Set C++ standard
target_compile_features(uavDemo PRIVATE cxx_std_11)

# Install rules
install(TARGETS uavDemo
    RUNTIME DESTINATION bin
)

# Configure qt.conf and copy plugins (Windows only)
if(WIN32)
    add_custom_command(TARGET uavDemo POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E echo "[Paths]" > $<TARGET_FILE_DIR:uavDemo>/qt.conf
        COMMAND ${CMAKE_COMMAND} -E echo "Prefix = ${QTROOT}" >> $<TARGET_FILE_DIR:uavDemo>/qt.conf
        COMMENT "Configuring qt.conf for uavDemo"
    )
    add_custom_command(TARGET uavDemo POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E make_directory $<TARGET_FILE_DIR:uavDemo>/sqldrivers
        COMMAND ${CMAKE_COMMAND} -E copy ${QTROOT}/plugins/sqldrivers/qsqlite.dll $<TARGET_FILE_DIR:uavDemo>/sqldrivers/
        COMMENT "Copying SQLite driver plugin"
    )
endif()