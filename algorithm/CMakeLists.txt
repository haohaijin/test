# Qt Dynamic Library

# Qt automoc/uic/rcc settings
set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTOUIC ON)
set(CMAKE_AUTORCC ON)
set(CMAKE_INCLUDE_CURRENT_DIR ON)

# Include directories
include_directories(${CMAKE_CURRENT_SOURCE_DIR})

# Define the library
add_library(uavAlgorithm SHARED
    uavAlgorithm.h
    uavAlgorithm.cpp
)

set_target_properties(uavAlgorithm PROPERTIES
    OUTPUT_NAME uavAlgorithm
    PREFIX ""
)

# Define ALGORITHM_EXPORTS when building the DLL
set_target_properties(uavAlgorithm PROPERTIES
    COMPILE_DEFINITIONS ALGORITHM_EXPORTS
)

# Set UTF-8 encoding for MSVC
if(MSVC)
    add_compile_options(/utf-8)
endif()

# Linux: hide symbols by default, only export via ALGORITHM_API
if(UNIX AND NOT APPLE)
    set_target_properties(uavAlgorithm PROPERTIES
        CXX_VISIBILITY_PRESET hidden
        VISIBILITY_INLINES_HIDDEN ON
    )
    target_compile_definitions(uavAlgorithm PRIVATE ALGORITHM_EXPORTS)
endif()

# Link Qt5 libraries
target_link_libraries(uavAlgorithm PRIVATE
    Qt5::Core
    Qt5::Xml
)

# Set library output directory
set_target_properties(uavAlgorithm PROPERTIES
    LIBRARY_OUTPUT_DIRECTORY ${CMAKE_LIBRARY_OUTPUT_DIRECTORY}
    RUNTIME_OUTPUT_DIRECTORY ${CMAKE_RUNTIME_OUTPUT_DIRECTORY}
)

# Install rules
install(TARGETS uavAlgorithm
    LIBRARY DESTINATION lib
    ARCHIVE DESTINATION lib
)

install(FILES uavAlgorithm.h DESTINATION include)