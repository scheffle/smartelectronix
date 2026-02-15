cmake_minimum_required(VERSION 4.0.0)

set(targetname "Cyanide")

set(${targetname}_sources
	CyanideAlgo.h
	CyanideCommon.h
	CyanideController.cpp
	CyanideProcessor.cpp
	ShaperView.cpp
	ShaperView.h
	Preview.cpp
	Preview.h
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

smtg_target_setup_universal_binary(${targetname})
