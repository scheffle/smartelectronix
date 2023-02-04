cmake_minimum_required(VERSION 3.5)

set(targetname "SupaPhaser")

set(${targetname}_sources
	ASupaPhaserAlgo.h
	ASupaPhaserAlgo.cpp
	ASupaPhaserController.cpp
	ASupaPhaserCommon.h
	ASupaPhaserProcessor.cpp
)

add_library(${targetname} STATIC ${${targetname}_sources})

target_compile_features(${targetname}
    PUBLIC
        cxx_std_17
)

target_link_libraries(${targetname}
    PRIVATE
        sdk
)

