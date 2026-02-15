cmake_minimum_required(VERSION 4.0.0)

set(targetname "SupaPhaser")

set(${targetname}_sources
	SupaPhaserAlgo.h
	SupaPhaserController.cpp
	SupaPhaserCommon.h
	SupaPhaserProcessor.cpp
	MultiStateButton.cpp
	MultiStateButton.h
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
