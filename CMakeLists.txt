cmake_minimum_required(VERSION 3.22)
project(WildPonyPlugins VERSION 0.1.0)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_OSX_DEPLOYMENT_TARGET "11.0" CACHE STRING "Minimum macOS version")

add_subdirectory(JUCE)

# Pro Tools (AAX) builds switch on once the Avid AAX SDK is available:
#   cmake -DAAX_SDK_PATH=/path/to/aax-sdk ...
set(WP_FORMATS VST3 Standalone)
if(APPLE)
    list(APPEND WP_FORMATS AU)
endif()
if(DEFINED AAX_SDK_PATH)
    juce_set_aax_sdk_path(${AAX_SDK_PATH})
    list(APPEND WP_FORMATS AAX)
endif()

# Shared Wild Pony look: logo and fonts, used by every plugin.
juce_add_binary_data(WildPonyAssets SOURCES
    Shared/Resources/wordmark.png
    Shared/Resources/Jost-Book.ttf
    Shared/Resources/Jost-Medium.ttf)

add_subdirectory(Mod)
add_subdirectory(Verb)
