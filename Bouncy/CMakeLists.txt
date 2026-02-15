cmake_minimum_required(VERSION 4.0.0)

set (targetname "Bouncy")

set (${targetname}_sources 
	BouncyAlgo.h 
	BouncyCommon.h 
	BouncyController.cpp 
	BouncyProcessor.cpp
)

add_library (${targetname} STATIC ${${targetname}_sources})

target_compile_features (${targetname} PUBLIC cxx_std_17)

target_link_libraries (${targetname}
	PRIVATE
		sdk
		vst3utils
)

smtg_target_setup_universal_binary(${targetname})
