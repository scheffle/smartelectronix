cmake_minimum_required(VERSION 3.14.0)

set(CMAKE_OSX_DEPLOYMENT_TARGET 10.14 CACHE STRING "")

set(vst3sdk_PATH "../vst3sdk" CACHE PATH "VST3 SDK Installation")
set(vst3utils_PATH "../vst3utils" CACHE PATH "Path to vst3utils")

if(NOT vst3sdk_PATH)
    message(FATAL_ERROR "You need to provide the path to the VST3 SDK via the variable vst3sdk_PATH !")
endif()
if(NOT vst3utils_PATH)
    message(FATAL_ERROR "You need to provide the path to vst3utils via the variable vst3utils_PATH !")
endif()

project(Smartelectronix VERSION 1.0.0)

set(SMTG_ENABLE_VST3_HOSTING_EXAMPLES 0)
set(SMTG_ENABLE_VST3_PLUGIN_EXAMPLES 0)
set(SMTG_ENABLE_VSTGUI_SUPPORT 1)
set(VSTGUI_ENABLE_DEPRECATED_METHODS 0)
set(VSTGUI_ENABLE_OPENGL_SUPPORT 0)
set(VSTGUI_ENABLE_XMLPARSER 0)
set(SMTG_CXX_STANDARD 17)

add_subdirectory("${vst3sdk_PATH}" ${PROJECT_BINARY_DIR}/vst3sdk)
smtg_enable_vst3_sdk()

add_subdirectory("${vst3utils_PATH}" ${PROJECT_BINARY_DIR}/vst3utils)

add_subdirectory(Bouncy)
add_subdirectory(CrazyIvan)
add_subdirectory(Cyanide2)
add_subdirectory(H2O)
add_subdirectory(Madshifta)
add_subdirectory(Smexoscope)
add_subdirectory(SupaPhaser)
add_subdirectory(SupaTrigga)

smtg_add_vst3plugin(Bram-Smartelectronix
	vst3/factory.cpp
	vst3/loadvst2state.h
)

smtg_target_add_plugin_resources(Bram-Smartelectronix
	RESOURCES
		"SupaPhaser/SupaPhaser.uidesc"
		"Madshifta/Madshifta.uidesc"
		"H2O/H2O.uidesc"
		"Cyanide2/Cyanide.uidesc"
		"Smexoscope/Smexoscope.uidesc"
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
	vst3utils
	Bouncy
	Cyanide
	CrazyIvan
	H2O
	Madshifta
	Smexoscope
	SupaPhaser
	SupaTrigga
)
