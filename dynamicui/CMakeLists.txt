# Qt Dynamic UI Library

# Qt automoc/uic/rcc settings
set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTOUIC ON)
set(CMAKE_AUTORCC ON)
set(CMAKE_INCLUDE_CURRENT_DIR ON)

# Include directories
include_directories(${CMAKE_CURRENT_SOURCE_DIR})

# Define the library
add_library(dynamicui SHARED
    DynamicFormGenerator.hpp
    DynamicFormGenerator.cpp
)

# Define DYNAMICUI_EXPORTS when building the DLL
set_target_properties(dynamicui PROPERTIES
    COMPILE_DEFINITIONS DYNAMICUI_EXPORTS
)

# Set UTF-8 encoding for MSVC
if(MSVC)
    add_compile_options(/utf-8)
endif()

# Link Qt5 libraries
target_link_libraries(dynamicui PRIVATE
    Qt5::Core
    Qt5::Gui
    Qt5::Widgets
)

# Set library output directory
set_target_properties(dynamicui PROPERTIES
    LIBRARY_OUTPUT_DIRECTORY ${CMAKE_LIBRARY_OUTPUT_DIRECTORY}
    RUNTIME_OUTPUT_DIRECTORY ${CMAKE_RUNTIME_OUTPUT_DIRECTORY}
    OUTPUT_NAME dynamicui
    PREFIX ""
)

# Install rules
install(TARGETS dynamicui
    LIBRARY DESTINATION lib
    ARCHIVE DESTINATION lib
)

install(FILES DynamicFormGenerator.hpp DESTINATION include)