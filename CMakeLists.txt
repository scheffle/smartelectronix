cmake_minimum_required(VERSION 4.0.0)

include(FetchContent)

set(CMAKE_OSX_DEPLOYMENT_TARGET 11 CACHE STRING "")

project(Smartelectronix VERSION 1.0.0)

set(SMTG_ENABLE_VST3_HOSTING_EXAMPLES 0)
set(SMTG_ENABLE_VST3_PLUGIN_EXAMPLES 0)
set(SMTG_ENABLE_VSTGUI_SUPPORT 1)
set(VSTGUI_ENABLE_DEPRECATED_METHODS 0)
set(VSTGUI_ENABLE_OPENGL_SUPPORT 0)
set(VSTGUI_ENABLE_XMLPARSER 0)
set(VSTGUI_UISCRIPTING 0)
set(VSTGUI_STANDALONE 0)
set(SMTG_CXX_STANDARD 17)

set(vst3sdk_PATH "" CACHE PATH "VST3 SDK Installation")
set(vst3utils_PATH "" CACHE PATH "Path to vst3utils")

if(NOT vst3sdk_PATH)
	FetchContent_Declare(
		vst3sdk
		GIT_REPOSITORY https://github.com/steinbergmedia/vst3sdk.git
		GIT_TAG v3.8.0_build_66
		GIT_SHALLOW true
	)
	
	FetchContent_MakeAvailable(vst3sdk)
	set(vst3sdk_PATH "${vst3sdk_SOURCE_DIR}")
else()
	add_subdirectory("${vst3sdk_PATH}" ${PROJECT_BINARY_DIR}/vst3sdk)
endif()
if(NOT vst3utils_PATH)
	FetchContent_Declare(
		vst3utils
		GIT_REPOSITORY https://github.com/scheffle/vst3utils.git
		GIT_TAG v1.2.0
		GIT_SHALLOW true
	)
	
	FetchContent_MakeAvailable(vst3utils)
	set(vst3utils_PATH "${vst3utils_SOURCE_DIR}")
else()
	add_subdirectory("${vst3utils_PATH}" ${PROJECT_BINARY_DIR}/vst3utils)
endif()

smtg_enable_vst3_sdk()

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
	README.md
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

set(VS_STARTUP_PROJECT Bram-Smartelectronix)
set_target_properties(Bram-Smartelectronix PROPERTIES XCODE_GENERATE_SCHEME YES)
