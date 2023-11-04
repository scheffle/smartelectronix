cmake_minimum_required(VERSION 3.5)

set(targetname "Smexoscope")

set(${targetname}_sources
	SmexoscopeCommon.h
	SmexoscopeController.cpp
	SmexoscopeProcessor.cpp
)

add_library(${targetname} STATIC ${${targetname}_sources})

target_compile_features(${targetname}
    PUBLIC
        cxx_std_17
)

target_link_libraries(${targetname}
    PRIVATE
        sdk
        vstgui_support
        vst3utils
)

