cmake_minimum_required(VERSION 3.13)
project(hollow_kingdom LANGUAGES C CXX)

if(NOT CMAKE_SIZEOF_VOID_P EQUAL 4)
	message(FATAL_ERROR "hollow_kingdom requires a 32-bit build. Configure with -A Win32")
endif()

include(FetchContent)

function(fetch_make_available dependency)
	FetchContent_GetProperties(${dependency})
	if(NOT ${dependency}_POPULATED)
		FetchContent_Populate(${dependency})
		add_subdirectory(
			${${dependency}_SOURCE_DIR}
			${${dependency}_BINARY_DIR}
			EXCLUDE_FROM_ALL
		)
	endif()
endfunction()

FetchContent_Declare(
	nlohmann_json
	GIT_REPOSITORY https://github.com/nlohmann/json.git
	GIT_TAG v3.11.3
	GIT_SHALLOW TRUE
)
fetch_make_available(nlohmann_json)

set(BUILD_SHARED_LIBS OFF CACHE BOOL "" FORCE)
set(ASSIMP_BUILD_STATIC_LIB ON CACHE BOOL "" FORCE)
set(ASSIMP_BUILD_TESTS OFF CACHE BOOL "" FORCE)
set(ASSIMP_BUILD_ASSIMP_TOOLS OFF CACHE BOOL "" FORCE)
set(ASSIMP_BUILD_SAMPLES OFF CACHE BOOL "" FORCE)
set(ASSIMP_INSTALL OFF CACHE BOOL "" FORCE)
set(ASSIMP_WARNINGS_AS_ERRORS OFF CACHE BOOL "" FORCE)
set(ASSIMP_BUILD_ZLIB ON CACHE BOOL "" FORCE)
set(ASSIMP_NO_EXPORT ON CACHE BOOL "" FORCE)
set(ASSIMP_BUILD_ALL_IMPORTERS_BY_DEFAULT OFF CACHE BOOL "" FORCE)
set(ASSIMP_BUILD_OBJ_IMPORTER ON CACHE BOOL "" FORCE)
FetchContent_Declare(
	assimp
	GIT_REPOSITORY https://github.com/assimp/assimp.git
	GIT_TAG v5.2.5
	GIT_SHALLOW TRUE
)
fetch_make_available(assimp)

add_executable(hollow_kingdom
	src/app.cpp
	src/core/camera.cpp
	src/core/camera.h
	src/core/glinit.cpp
	src/core/glinit.h
	src/core/material.cpp
	src/core/material.h
	src/core/mesh.cpp
	src/core/mesh.h
	src/core/model.cpp
	src/core/model.h
	src/core/path_utils.cpp
	src/core/path_utils.h
	src/core/python.cpp
	src/core/python.h
	src/core/primitives.cpp
	src/core/primitives.h
	src/core/q3map.cpp
	src/core/q3map.h
	src/core/renderer.cpp
	src/core/renderer.h
	src/core/shader.cpp
	src/core/shader.h
	src/core/texture.cpp
	src/core/texture.h
	src/core/transform.h
	src/core/ui.cpp
	src/core/ui.h
	src/core/window/window.cpp
	src/core/window/window.h
	src/core/entity.cpp
	src/core/miniaudio.c
	third_party/glext.h
	third_party/wglext.h
	third_party/stb_image.h
	third_party/nuklear.h
	third_party/KHR/khrplatform.h
)

target_include_directories(hollow_kingdom PRIVATE
	${CMAKE_CURRENT_SOURCE_DIR}/src
	${CMAKE_CURRENT_SOURCE_DIR}/src/core
	${CMAKE_CURRENT_SOURCE_DIR}/third_party
)
target_compile_features(hollow_kingdom PRIVATE cxx_std_11)
target_compile_definitions(hollow_kingdom PRIVATE UNICODE _UNICODE)
target_link_libraries(hollow_kingdom PRIVATE
	opengl32
	gdi32
	nlohmann_json::nlohmann_json
	assimp
)

add_custom_command(TARGET hollow_kingdom POST_BUILD
	COMMAND ${CMAKE_COMMAND} -E copy_directory
		${CMAKE_CURRENT_SOURCE_DIR}/shaders
		$<TARGET_FILE_DIR:hollow_kingdom>/shaders
	COMMAND ${CMAKE_COMMAND} -E copy_directory
		${CMAKE_CURRENT_SOURCE_DIR}/assets/wrackdm17
		$<TARGET_FILE_DIR:hollow_kingdom>/assets/wrackdm17
)

if(MSVC)
	target_compile_options(hollow_kingdom PRIVATE /W4 /permissive-)
	set_target_properties(hollow_kingdom PROPERTIES
		VS_DEBUGGER_WORKING_DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR}
	)
endif()
