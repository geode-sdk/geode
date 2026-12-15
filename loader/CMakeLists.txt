cmake_minimum_required(VERSION 3.21 FATAL_ERROR)
cmake_policy(SET CMP0097 NEW)

project(geode-loader VERSION ${GEODE_VERSION} LANGUAGES C CXX)
if (GEODE_VERSION_TAG_TYPE)
	if (GEODE_VERSION_TAG_NUMBER)
		set(PROJECT_VERSION_TAG_CONSTR "geode::VersionTag(geode::VersionTag::${GEODE_VERSION_TAG_TYPE}, ${GEODE_VERSION_TAG_NUMBER})")
	else()
		set(PROJECT_VERSION_TAG_CONSTR "geode::VersionTag::${GEODE_VERSION_TAG_TYPE}")
	endif()
else()
	set(PROJECT_VERSION_TAG_CONSTR "std::nullopt")
endif()

if (GEODE_VERSION_TAG)
	set(PROJECT_VERSION_SUFFIX "-${GEODE_VERSION_TAG}" CACHE INTERNAL "" )
else()
	set(PROJECT_VERSION_SUFFIX "" CACHE INTERNAL "" )
endif()

# https://stackoverflow.com/a/63924044/9124836
# https://stackoverflow.com/a/72396471

if (NOT DEFINED GEODE_COMMIT_HASH)
	execute_process(
		COMMAND git describe --always --dirty
		WORKING_DIRECTORY ${CMAKE_SOURCE_DIR}
		OUTPUT_VARIABLE GEODE_COMMIT_HASH
		OUTPUT_STRIP_TRAILING_WHITESPACE
		ERROR_QUIET
	)
endif()

if (NOT GEODE_COMMIT_HASH)
	set(GEODE_COMMIT_HASH "(?)")
endif()

if (NOT DEFINED GEODE_BINDINGS_COMMIT_HASH)
	execute_process(
		COMMAND git describe --always --dirty
		WORKING_DIRECTORY ${GEODE_BINDINGS_REPO_PATH}
		OUTPUT_VARIABLE GEODE_BINDINGS_COMMIT_HASH
		OUTPUT_STRIP_TRAILING_WHITESPACE
		ERROR_QUIET
	)
endif()

if (NOT GEODE_BINDINGS_COMMIT_HASH)
	set(GEODE_BINDINGS_COMMIT_HASH "(?)")
endif()

# Package info file for internal representation
set(GEODE_RESOURCES_PATH ${CMAKE_CURRENT_SOURCE_DIR}/resources)
configure_file(resources/mod.json.in ${CMAKE_CURRENT_SOURCE_DIR}/resources/mod.json)
file(READ resources/mod.json LOADER_MOD_JSON)
configure_file(${GEODE_ROOT_PATH}/VERSION ${GEODE_RESOURCES_PATH}/version COPYONLY)
configure_file(${GEODE_RESOURCES_PATH}/about.md.in ${GEODE_RESOURCES_PATH}/about.md NEWLINE_STYLE LF)
configure_file(${GEODE_ROOT_PATH}/CHANGELOG.md ${GEODE_RESOURCES_PATH}/changelog.md NEWLINE_STYLE LF)
configure_file(${GEODE_RESOURCES_PATH}/support.md.in ${GEODE_RESOURCES_PATH}/support.md NEWLINE_STYLE LF)
configure_file(src/internal/about.cpp.in ${CMAKE_CURRENT_SOURCE_DIR}/src/internal/about.cpp)

# Source files
file(GLOB SOURCES CONFIGURE_DEPENDS 
	src/cocos2d-ext/*.cpp
	src/cocos2d-ext/zip/*.cpp
	src/core/*.cpp
	src/hooks/*.cpp
	src/hooks/neops/*.cpp
	src/hooks/levels/*.cpp
	src/hooks/levels/world/*.cpp
	src/hooks/modify/*.cpp
	src/hooks/fixes/*.cpp
	src/hooks/fixes/hooks/*.cpp
	src/ids/*.cpp
	src/internal/*.cpp
	src/server/*.cpp
	src/loader/*.cpp
	src/load.cpp
	src/utils/*.cpp
	src/ui/*.cpp
	src/ui/nodes/*.cpp
	src/ui/other/*.cpp
	src/ui/mods/*.cpp
	src/ui/mods/list/*.cpp
	src/ui/mods/popups/*.cpp
	src/ui/mods/events/*.cpp
	src/ui/mods/sources/*.cpp
	src/ui/mods/settings/*.cpp
	src/ui/mods/test/*.cpp
	src/ui/*.cpp
	hash/hash.cpp
)

# Include modifications in Geode Loader
list(APPEND SOURCES ${MODIFICATION_SOURCES})
# Obj-c sources
if ("${CMAKE_SYSTEM_NAME}" STREQUAL "iOS" OR IOS)
	file(GLOB OBJC_SOURCES CONFIGURE_DEPENDS
		src/platform/ios/*.mm
		src/load.mm
		src/hooks/*.mm
	)
else()
	file(GLOB OBJC_SOURCES CONFIGURE_DEPENDS
		src/platform/mac/*.mm
		src/load.mm
		src/hooks/*.mm
	)
endif()

set_source_files_properties(${OBJC_SOURCES} PROPERTIES
	SKIP_PRECOMPILE_HEADERS ON
	SKIP_UNITY_BUILD_INCLUSION ON
)

if (WIN32)
	# This allows you to compile in debug mode
	add_compile_definitions(_HAS_ITERATOR_DEBUGGING=0)
	add_definitions(-D_HAS_ITERATOR_DEBUGGING=0)
endif()


# Add platform sources
if (WIN32)

	file(GLOB WIN_SOURCES CONFIGURE_DEPENDS 
		src/platform/windows/*.cpp
	)
	list(APPEND SOURCES ${WIN_SOURCES})

elseif("${CMAKE_SYSTEM_NAME}" STREQUAL "iOS" OR IOS)
	file(GLOB IOS_SOURCES CONFIGURE_DEPENDS
		src/platform/ios/*.cpp
		src/platform/mac/Cocos2d.cpp # identical on ios, so we just use the mac one
	)
	list(APPEND SOURCES ${IOS_SOURCES})
	list(APPEND SOURCES ${OBJC_SOURCES})

elseif(APPLE)
	file(GLOB MAC_SOURCES CONFIGURE_DEPENDS
		src/platform/mac/*.cpp
	)
	list(APPEND SOURCES ${MAC_SOURCES})
	list(APPEND SOURCES ${OBJC_SOURCES})

elseif(ANDROID)

	file(GLOB ANDROID_SOURCES CONFIGURE_DEPENDS
		src/platform/android/*.cpp
	)
	list(APPEND SOURCES ${ANDROID_SOURCES})

endif()

# Embed version info in binary
if (WIN32)
	configure_file(src/platform/windows/info.rc.in info.rc)
	set(SOURCES ${SOURCES} ${CMAKE_CURRENT_BINARY_DIR}/info.rc)
endif()


if (ANDROID)
	CPMAddPackage("gh:geode-sdk/libunwindstack#876b46d")
endif()

add_library(${PROJECT_NAME} SHARED ${SOURCES})

target_compile_features(${PROJECT_NAME} PUBLIC cxx_std_23)

file(MAKE_DIRECTORY "${GEODE_BIN_PATH}/nightly")

# Prevent SDK from activating a loader build
set_target_properties(${PROJECT_NAME} PROPERTIES
	PREFIX ""
	OUTPUT_NAME ${GEODE_OUTPUT_NAME}
	# i'm going to say a slur that not a single soul has uttered in the last 200 years
	LIBRARY_OUTPUT_DIRECTORY_RELWITHDEBINFO "${GEODE_BIN_PATH}/nightly"
	RUNTIME_OUTPUT_DIRECTORY_RELWITHDEBINFO "${GEODE_BIN_PATH}/nightly"
	ARCHIVE_OUTPUT_DIRECTORY_RELWITHDEBINFO "${GEODE_BIN_PATH}/nightly"
	LIBRARY_OUTPUT_DIRECTORY_RELEASE "${GEODE_BIN_PATH}/nightly"
	RUNTIME_OUTPUT_DIRECTORY_RELEASE "${GEODE_BIN_PATH}/nightly"
	ARCHIVE_OUTPUT_DIRECTORY_RELEASE "${GEODE_BIN_PATH}/nightly"
	LIBRARY_OUTPUT_DIRECTORY_MINSIZEREL "${GEODE_BIN_PATH}/nightly"
	RUNTIME_OUTPUT_DIRECTORY_MINSIZEREL "${GEODE_BIN_PATH}/nightly"
	ARCHIVE_OUTPUT_DIRECTORY_MINSIZEREL "${GEODE_BIN_PATH}/nightly"
	LIBRARY_OUTPUT_DIRECTORY "${GEODE_BIN_PATH}/nightly"
	RUNTIME_OUTPUT_DIRECTORY "${GEODE_BIN_PATH}/nightly"
	ARCHIVE_OUTPUT_DIRECTORY "${GEODE_BIN_PATH}/nightly"
)

if (GEODE_NO_UNDEFINED_VIRTUALS)
	target_compile_definitions(${PROJECT_NAME} PUBLIC GEODE_NO_UNDEFINED_VIRTUALS)
endif()

# Package resources for UI
package_geode_resources_now(
	${PROJECT_NAME}
	${CMAKE_CURRENT_SOURCE_DIR}/resources
	${GEODE_BIN_PATH}/nightly/resources
	${CMAKE_CURRENT_SOURCE_DIR}/src/internal/resources.hpp
)

if (APPLE) 
	# I don't care a single bit where to put this
	file(COPY ${GEODE_LOADER_PATH}/include/link/macos/libfmod.dylib DESTINATION ${GEODE_BIN_PATH}/nightly)
endif()

if (ANDROID)
	# needed to define some opengl functions
	target_link_libraries(${PROJECT_NAME} EGL)

	target_link_libraries(${PROJECT_NAME} unwindstack)
endif()

target_include_directories(${PROJECT_NAME} PRIVATE
	src/
	src/loader/
	src/internal/
	src/platform/
	src/gui/
	hash/
	./
)

if (APPLE)
	# For profiling
	# target_compile_options(${PROJECT_NAME} PUBLIC "-ftime-trace")
	# target_link_options(${PROJECT_NAME} PRIVATE "-Wl,-e,_dynamicInit")
	#set_property(TARGET ${PROJECT_NAME} PROPERTY RULE_LAUNCH_COMPILE "${CMAKE_COMMAND} -E time")
endif()

if (ANDROID)
	if (CMAKE_BUILD_TYPE STREQUAL "Release")
		add_custom_command(
			TARGET "${PROJECT_NAME}" POST_BUILD
			DEPENDS "${PROJECT_NAME}"
			COMMAND $<$<CONFIG:release>:${CMAKE_STRIP}>
			ARGS -S $<TARGET_FILE:${PROJECT_NAME}>
		)
	endif()
endif()

target_compile_definitions(${PROJECT_NAME} PUBLIC GEODE_EXPORTING MAT_JSON_EXPORTING)

target_compile_definitions(${PROJECT_NAME} PRIVATE
	GEODE_EXPOSE_SECRET_INTERNALS_IN_HEADERS_DO_NOT_DEFINE_PLEASE
	_CRT_SECURE_NO_WARNINGS
)

# set GEODE_MOD_ID for loader itself
target_compile_definitions(${PROJECT_NAME} PRIVATE GEODE_MOD_ID="geode.loader")

# fixes warnings about mismatch in visibility/dllimport
target_compile_definitions(GeodeBindings PRIVATE GEODE_EXPORTING)

# These are only needed for building source :-)
if (NOT GEODE_BUILDING_DOCS)
	# Markdown support
	CPMAddPackage("gh:mity/md4c@0.6.0")

	# Zip support (needed for in-memory streams, which zlib's minizip doesn't support)
	set(MZ_ZSTD ON CACHE INTERNAL "")
	set(MZ_LZMA OFF CACHE INTERNAL "")
	set(MZ_BZIP2 OFF CACHE INTERNAL "")
	set(MZ_OPENSSL OFF CACHE INTERNAL "")
	set(MZ_LIBBSD OFF CACHE INTERNAL "")
	set(MZ_FETCH_LIBS ON CACHE INTERNAL "" FORCE)
	set(MZ_ZLIB_FLAVOR "zlib" CACHE INTERNAL "")
	set(SKIP_INSTALL_ALL ON CACHE INTERNAL "")
	set(MZ_FORCE_FETCH_LIBS OFF CACHE INTERNAL "" FORCE)
	# sets ZLIB_LIBRARY and ZLIB_INCLUDE_DIR
	include(DownloadNetLibs.cmake)
	
	CPMAddPackage("gh:geode-sdk/minizip-ng#86663d7")

	# Silence warnings from dependencies
	include(CheckCXXCompilerFlag)
	check_cxx_compiler_flag(-Wno-everything SUPPORTS_W_NO_EVERYTHING)
	if (SUPPORTS_W_NO_EVERYTHING)
		if (TARGET md4c)
			target_compile_options(md4c PRIVATE -Wno-everything)
		endif()
		if (TARGET zlib)
			target_compile_options(zlib PRIVATE -Wno-everything)
		endif()
		if (TARGET zlibstatic)
			get_property(zlibstatic_ALIASED TARGET zlibstatic PROPERTY ALIASED_TARGET)
			if ("${zlibstatic_ALIASED}" STREQUAL "")
				target_compile_options(zlibstatic PRIVATE -Wno-everything)
			endif()
		endif()
	endif()

	set(SIMDUTF_TESTS OFF)
	set(SIMDUTF_TOOLS OFF)
	set(SIMDUTF_CXX_STANDARD 23)
	CPMAddPackage("gh:simdutf/simdutf@9.3.2")
	CPMAddPackage("gh:fastfloat/fast_float@8.3.2")

	target_include_directories(${PROJECT_NAME} PRIVATE ${md4c_SOURCE_DIR}/src)

	target_link_libraries(${PROJECT_NAME} md4c minizip simdutf fast_float)
endif()

target_link_libraries(${PROJECT_NAME} TulipHook geode-sdk mat-json-impl)

# always use unity builds for some dependencies
if (TARGET md4c)
	set_target_properties(md4c PROPERTIES UNITY_BUILD ON UNITY_BUILD_BATCH_SIZE 64)
endif()
if (TARGET minizip)
	set_target_properties(minizip PROPERTIES UNITY_BUILD ON UNITY_BUILD_BATCH_SIZE 64)
endif()
set_target_properties(mat-json-impl PROPERTIES UNITY_BUILD ON UNITY_BUILD_BATCH_SIZE 64)

# unity build for geode
if (GEODE_UNITY_BUILD)
	set_target_properties(${PROJECT_NAME} PROPERTIES
		UNITY_BUILD ON
		UNITY_BUILD_BATCH_SIZE 32
		UNITY_BUILD_UNIQUE_ID "GEODE_UNITY_NS_ID"
	)
endif()

if (MSVC)
	# Disable outputting .exp file
	include(CheckLinkerFlag)
	check_linker_flag(CXX /NOEXP SUPPORTS_NOEXP)
	if (SUPPORTS_NOEXP)
		target_link_options(${PROJECT_NAME} PRIVATE /NOEXP)
	endif()
endif()

if (WIN32)
	# allows forward compat on windows
	if (MSVC)
		target_link_options(${PROJECT_NAME} PRIVATE /DELAYLOAD:libcocos2d.dll /DELAYLOAD:libExtensions.dll)
	elseif(CMAKE_CXX_COMPILER_ID MATCHES "Clang")
		target_link_options(${PROJECT_NAME} PRIVATE "-Wl,/delayload:libcocos2d.dll" "-Wl,/delayload:libExtensions.dll" "-Wl,/errorlimit:0")
	else()
		message(FATAL_ERROR "Unable to set DELAYLOAD! This is essential for Geode forward compatibility to work.")
	endif()
endif()

# Use precompiled headers for faster builds
if (NOT GEODE_DISABLE_PRECOMPILED_HEADERS)
	target_precompile_headers(${PROJECT_NAME} PRIVATE
		"${CMAKE_CURRENT_SOURCE_DIR}/include/Geode/Geode.hpp"
	)
endif()

# Create launcher
if (APPLE)

	if("${CMAKE_SYSTEM_NAME}" STREQUAL "iOS" OR IOS)
		# Used for File Picker API
		find_library(UNIFORM_TYPE_IDENTIFIERS_FRAMEWORK UniformTypeIdentifiers)
		target_link_libraries(${PROJECT_NAME} ${UNIFORM_TYPE_IDENTIFIERS_FRAMEWORK})
	else()
		set_target_properties(geode-loader PROPERTIES 
			SYSTEM_NAME MacOS
			OSX_DEPLOYMENT_TARGET 11.0
			APPLE_SILICON_PROCESSOR x86_64
		)

		# geodebootstrapper is unused on ios
		add_subdirectory(launcher/mac)
		set(LAUNCHER_TARGET GeodeBootstrapper)
	endif()
elseif (WIN32)
	add_subdirectory(launcher/windows)

	target_link_libraries(${PROJECT_NAME} dbghelp winmm xinput)

	target_compile_definitions(${PROJECT_NAME} PUBLIC ISOLATION_AWARE_ENABLED=1)

	# disable "skipping imported DllMain symbol" warning for xinput
	if (MSVC)
		target_link_options(${PROJECT_NAME} PUBLIC "/IGNORE:importeddllmain")
	elseif(CMAKE_CXX_COMPILER_ID MATCHES "Clang")
		target_link_options(${PROJECT_NAME} PUBLIC "-Wl,/IGNORE:importeddllmain")
	endif()

	set(LAUNCHER_TARGET ProxyLoader Updater)
endif()

add_subdirectory(test)

# Add install target using CLI
if (NOT GEODE_BUILDING_DOCS)
	execute_process(
		COMMAND ${GEODE_CLI} profile path -d
		OUTPUT_VARIABLE GEODE_PROFILE_GD_PATH
		RESULT_VARIABLE GEODE_PROFILE_GD_PATH_RESULT
	)
	if (${GEODE_PROFILE_GD_PATH_RESULT} EQUAL 0)
		string(STRIP ${GEODE_PROFILE_GD_PATH} GEODE_PROFILE_GD_PATH)
		install(
			TARGETS geode-loader ${LAUNCHER_TARGET}
			RUNTIME
			DESTINATION "${GEODE_PROFILE_GD_PATH}"
		)
		file(GLOB RESOURCE_FILES ${GEODE_BIN_PATH}/nightly/resources/*.*)
		install(
			FILES ${RESOURCE_FILES}
			DESTINATION "${GEODE_PROFILE_GD_PATH}/geode/resources/geode.loader"
		)
	endif()
endif()
