cmake_minimum_required(VERSION 3.14.0)

set(CMAKE_OSX_DEPLOYMENT_TARGET 10.14 CACHE STRING "")

set(vst3sdk_SOURCE_DIR ../vst3sdk CACHE PATH "VST3 SDK Installation")
if(NOT vst3sdk_SOURCE_DIR)
    message(FATAL_ERROR "Path to VST3 SDK is empty!")
endif()

project(Smartelectronix VERSION 1.0.0)

add_subdirectory(${vst3sdk_SOURCE_DIR} ${PROJECT_BINARY_DIR}/vst3sdk)
smtg_enable_vst3_sdk()

add_subdirectory(CrazyIvan)
add_subdirectory(Cyanide2)
add_subdirectory(H2O)
add_subdirectory(Madshifta)
add_subdirectory(SupaPhaser)
add_subdirectory(SupaTrigga)

smtg_add_vst3plugin(Bram-Smartelectronix
	vst3/factory.cpp
	vst3/normplain.h
	vst3/paramdesc.h
	vst3/parameter.cpp
	vst3/parameter.h
)

smtg_target_add_plugin_resources(Bram-Smartelectronix
	RESOURCES
		"SupaPhaser/SupaPhaser.uidesc"
		"Madshifta/Madshifta.uidesc"
		"H2O/H2O.uidesc"
		"Cyanide2/Cyanide.uidesc"
)

smtg_target_add_plugin_resources(Bram-Smartelectronix
	RESOURCES
		"fonts/Warenhaus-Standard.otf"
	OUTPUT_SUBDIRECTORY 
		"Fonts"
)


target_compile_features(Bram-Smartelectronix
    PUBLIC
        cxx_std_17
)

target_link_libraries(Bram-Smartelectronix PRIVATE 
	sdk 
	SupaPhaser
	SupaTrigga
	Madshifta
	H2O
	Cyanide
	CrazyIvan
)
