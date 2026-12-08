cmake_minimum_required(VERSION 3.25 FATAL_ERROR)

set(CMAKE_MSVC_DEBUG_INFORMATION_FORMAT Embedded)
cmake_policy(SET CMP0141 NEW)

set(BUILD_SHARED_LIBS OFF CACHE BOOL "Build libraries static" FORCE)

# Docs flags
if (GEODE_BUILDING_DOCS)
	set(GEODE_DISABLE_CLI_CALLS ON)
	set(GEODE_DISABLE_PRECOMPILED_HEADERS ON)
	set(CMAKE_EXPORT_COMPILE_COMMANDS ON)
	set(GEODE_DONT_BUILD_TEST_MODS ON)
endif()

option(GEODE_UNITY_BUILD "Enables unity builds" OFF)
option(GEODE_SET_TARGET_AS_SYSTEM "Sets the target include directories for Geode as SYSTEM, silencing Geode related warning on mod build." OFF)
option(GEODE_NO_PUGIXML_HEADER "Makes the pugixml.hpp and DS_Dictionary.h headers in Geode blank" OFF)

# Check if git is installed, raise a fatal error if not
find_program(GIT_EXECUTABLE git)
if (NOT GIT_EXECUTABLE)
	message(FATAL_ERROR "Git not found! Please install Git and try again.\nhttps://git-scm.com/")
endif()

# Read version
file(READ VERSION GEODE_VERSION)
string(STRIP "${GEODE_VERSION}" GEODE_VERSION)
set(GEODE_VERSION "${GEODE_VERSION}" CACHE INTERNAL "Geode version")
set(GEODE_VERSION_FULL "${GEODE_VERSION}" CACHE INTERNAL "Geode version full")

# Check if version has a tag like v1.0.0-alpha
string(FIND ${GEODE_VERSION} "-" GEODE_VERSION_HAS_TAG)
if (NOT ${GEODE_VERSION_HAS_TAG} EQUAL "-1")
	string(REGEX MATCH "[a-z]+(\.[0-9]+)?$" GEODE_VERSION_TAG ${GEODE_VERSION})
	string(SUBSTRING "${GEODE_VERSION}" 0 ${GEODE_VERSION_HAS_TAG} GEODE_VERSION)
	string(FIND ${GEODE_VERSION_TAG} "." GEODE_VERSION_TAG_HAS_NUMBER)

	# Extract tag type and number from tag
	if (NOT ${GEODE_VERSION_TAG_HAS_NUMBER} EQUAL "-1")
		string(SUBSTRING "${GEODE_VERSION_TAG}" 0 ${GEODE_VERSION_TAG_HAS_NUMBER} GEODE_VERSION_TAG_TYPE)
		math(EXPR GEODE_VERSION_TAG_HAS_NUMBER "${GEODE_VERSION_TAG_HAS_NUMBER} + 1")
		string(SUBSTRING "${GEODE_VERSION_TAG}" ${GEODE_VERSION_TAG_HAS_NUMBER} -1 GEODE_VERSION_TAG_NUMBER)
	else()
		set(GEODE_VERSION_TAG_TYPE "${GEODE_VERSION_TAG}")
		set(GEODE_VERSION_TAG_NUMBER "")
	endif()

	# Capitalize first letter of tag type
	string(SUBSTRING ${GEODE_VERSION_TAG_TYPE} 0 1 FIRST_LETTER)
	string(TOUPPER ${FIRST_LETTER} FIRST_LETTER)
	string(REGEX REPLACE "^.(.*)" "${FIRST_LETTER}\\1" GEODE_VERSION_TAG_TYPE "${GEODE_VERSION_TAG_TYPE}")

	message(STATUS "Version: ${GEODE_VERSION}, tag: ${GEODE_VERSION_TAG} (type: ${GEODE_VERSION_TAG_TYPE}, number: ${GEODE_VERSION_TAG_NUMBER})")
else()
	set(GEODE_VERSION_TAG "")
	set(GEODE_VERSION_TAG_TYPE "")
	set(GEODE_VERSION_TAG_NUMBER "")

	message(STATUS "Version: ${GEODE_VERSION}")
endif()

include(cmake/CPM.cmake)

if (NOT DEFINED CPM_SOURCE_CACHE)
	message(NOTICE "Not using CPM cache (CPM_SOURCE_CACHE). "
		"It is recommended to use it to improve configure times.")
endif()

# Allow users to have their own copy of bindings that can be overwritten with a CMake option.
# If the option is not provided, by default just clone bindings with CPM and use that
if (DEFINED ENV{GEODE_BINDINGS_REPO_PATH})
	set(temp $ENV{GEODE_BINDINGS_REPO_PATH})
	# this is so stupid i hate windows paths
	string(REPLACE "\\" "/" GEODE_BINDINGS_REPO_PATH ${temp})
endif()

if (GEODE_BINDINGS_REPO_PATH)
  file(GLOB GEODE_BINDINGS_CONTENTS "${GEODE_BINDINGS_REPO_PATH}/*")
  list(LENGTH GEODE_BINDINGS_CONTENTS GEODE_BINDINGS_COUNT)

  if(GEODE_BINDINGS_COUNT EQUAL 0)
    set(GEODE_BINDINGS_REPO_PATH "")
  endif()

  if (EXISTS "${GEODE_BINDINGS_REPO_PATH}/.pull-latest-promise")
    find_package(Git)
    if (Git_FOUND)
      message(DEBUG "Found pull promise, updating bindings to latest")
      execute_process(
        COMMAND ${GIT_EXECUTABLE} pull
        WORKING_DIRECTORY "${GEODE_BINDINGS_REPO_PATH}"
        ERROR_QUIET
      )
      file(REMOVE "${GEODE_BINDINGS_REPO_PATH}/.pull-latest-promise")
    endif()
  endif()
endif()

if (NOT GEODE_BINDINGS_REPO_PATH)
	message(STATUS
		"No override path for bindings provided, using CPM to clone default. "
		"If you would like to use a separate clone of the bindings repo "
		"(for example in order to be able to efficiently change and "
		"contribute new bindings) then set GEODE_BINDINGS_REPO_PATH to where you have "
		"cloned the repository (system environment variables are supported)."
	)
	CPMAddPackage(NAME "bindings"
		GITHUB_REPOSITORY "geode-sdk/bindings"
		GIT_TAG "main"
		DOWNLOAD_ONLY YES
		NO_CACHE YES
	)
	set(GEODE_BINDINGS_REPO_PATH ${bindings_SOURCE_DIR})
else()
	message(STATUS "Using ${GEODE_BINDINGS_REPO_PATH} for bindings repo")
endif()

project(geode-sdk VERSION ${GEODE_VERSION} LANGUAGES CXX C)

if (NOT GEODE_DONT_USE_CCACHE)
	message(STATUS "Looking for ccache/sccache")
	if (DEFINED CMAKE_C_COMPILER_LAUNCHER OR DEFINED CMAKE_CXX_COMPILER_LAUNCHER)
		message(STATUS "Looking for ccache/sccache - detecting variant")
		if (DEFINED CMAKE_C_COMPILER_LAUNCHER AND DEFINED CMAKE_CXX_COMPILER_LAUNCHER AND
			CMAKE_C_COMPILER_LAUNCHER STREQUAL CMAKE_CXX_COMPILER_LAUNCHER)
			if (CMAKE_CXX_COMPILER_LAUNCHER MATCHES "sccache(|.exe)$")
				message(STATUS "Looking for ccache/sccache - detected sccache")
				set(GEODE_CCACHE_VARIANT "sccache")
			elseif(CMAKE_CXX_COMPILER_LAUNCHER MATCHES "ccache(|.exe)$")
				message(STATUS "Looking for ccache/sccache - detected ccache")
				set(GEODE_CCACHE_VARIANT "ccache")
			else()
				message(STATUS "Looking for ccache/sccache - none (custom compiler launcher: {CMAKE_C_COMPILER_LAUNCHER}, {CMAKE_CXX_COMPILER_LAUNCHER})")
			endif()
		else()
			message(STATUS "Looking for ccache/sccache - skipped (custom compiler launcher: {CMAKE_C_COMPILER_LAUNCHER}, {CMAKE_CXX_COMPILER_LAUNCHER})")
		endif()
	elseif (CMAKE_GENERATOR MATCHES "Visual Studio")
		message(STATUS "Looking for ccache/sccache - skipped (Visual Studio generator)")
	else()
		find_program(GEODE_CCACHE NAMES sccache ccache)
		if (GEODE_CCACHE)
			if (${GEODE_CCACHE} MATCHES "sccache(|.exe)$")
				set(GEODE_CCACHE_VARIANT "sccache")
			else()
				set(GEODE_CCACHE_VARIANT "ccache")
			endif()
			message(STATUS "Looking for ccache/sccache - found ${GEODE_CCACHE_VARIANT} (${GEODE_CCACHE})")
			message(NOTICE "Compiler launcher not set but ccache/sccache was found. "
				"Setting compiler launcher to that")
			set(CMAKE_C_COMPILER_LAUNCHER "${GEODE_CCACHE}" PARENT_SCOPE)
			set(CMAKE_CXX_COMPILER_LAUNCHER "${GEODE_CCACHE}" PARENT_SCOPE)
		else()
			message(STATUS "Looking for ccache/sccache - not found")
		endif()
		unset(GEODE_CCACHE)
	endif()
else()
	message(STATUS "Not looking for ccache because GEODE_DONT_USE_CCACHE was ON")
endif()

if (DEFINED GEODE_CCACHE_VARIANT)
	if (NOT DEFINED GEODE_DISABLE_PRECOMPILED_HEADERS)
		if (${GEODE_CCACHE_VARIANT} STREQUAL "sccache" AND CMAKE_CXX_COMPILER_ID STREQUAL "Clang")
			if (APPLE AND DEFINED CMAKE_OSX_ARCHITECTURES AND (CMAKE_OSX_ARCHITECTURES STREQUAL "arm64;x86_64" OR CMAKE_OSX_ARCHITECTURES STREQUAL "x86_64;arm64"))
				message(NOTICE "Using ${GEODE_CCACHE_VARIANT} with ${CMAKE_CXX_COMPILER_ID} while building multiple architectures, PCH will be disabled due to issues with sccache.")
				message("(You can override this by setting GEODE_DISABLE_PRECOMPILED_HEADERS to ON).")

				set(GEODE_DISABLE_PRECOMPILED_HEADERS ON)
			else()
				message(NOTICE "Using ${GEODE_CCACHE_VARIANT} with ${CMAKE_CXX_COMPILER_ID}, PCH will be enabled.")
				set(GEODE_DISABLE_PRECOMPILED_HEADERS OFF)
			endif()
		else()
			message(NOTICE "Using ${GEODE_CCACHE_VARIANT} with ${CMAKE_CXX_COMPILER_ID}, PCH will be disabled.")
			set(GEODE_DISABLE_PRECOMPILED_HEADERS ON)
		endif()
	endif()
else()
	if (APPLE)
		# when building for multiple architectures, a caching compiler is not recommended
		message(NOTICE "Not using a caching compiler (ccache/sccache).")
	else()
		message(NOTICE "Not using a caching compiler (ccache/sccache). "
			"It is recommended to install one to improve build times.")
		message(NOTICE "We recommend sccache, check its README for installation instructions, "
			"normally you can just use your usual package manager (e.g. 'scoop install sccache').")
	endif()

	if (NOT DEFINED GEODE_DISABLE_PRECOMPILED_HEADERS)
		message(NOTICE "Because of this, PCH will be enabled.")
		set(GEODE_DISABLE_PRECOMPILED_HEADERS OFF)
	endif()
endif()

if (NOT DEFINED GEODE_DISABLE_PRECOMPILED_HEADERS)
	set(GEODE_DISABLE_PRECOMPILED_HEADERS OFF)
endif()

if (GEODE_DISABLE_PRECOMPILED_HEADERS)
	message(STATUS "Pre-compiled headers - OFF")
else()
	message(STATUS "Pre-compiled headers - ON")
endif()

add_library(${PROJECT_NAME} INTERFACE)

# Rerun CMake on VERSION file change
set_target_properties(${PROJECT_NAME} PROPERTIES CMAKE_CONFIGURE_DEPENDS VERSION)

target_compile_definitions(${PROJECT_NAME} INTERFACE -DPROJECT_NAME=${CMAKE_PROJECT_NAME})

set(GEODE_BIN_PATH ${CMAKE_CURRENT_SOURCE_DIR}/bin)
set(GEODE_LOADER_PATH ${CMAKE_CURRENT_SOURCE_DIR}/loader)
set(GEODE_ROOT_PATH ${CMAKE_CURRENT_SOURCE_DIR})

include(cmake/Platform.cmake)
include(cmake/GeodeFile.cmake)
include(cmake/AIAgentDetection.cmake)

# there is now a script that runs over these lines to determine the gd version
# so please update them when you set the game version

# begin GEODE_GD_VERSION
# win:     2.2091
# mac:     2.2091
# ios:     2.2091
# android: 2.2091
# end GEODE_GD_VERSION

if (NOT DEFINED GEODE_GD_VERSION)
	set(GEODE_GD_VERSION 2.2091 CACHE INTERNAL "Geode GD Version")
	set(GEODE_COMP_GD_VERSION 22091 CACHE INTERNAL "Geode Comparable GD Version")
endif()

target_compile_definitions(
	${PROJECT_NAME} INTERFACE
	GEODE_GD_VERSION=${GEODE_GD_VERSION}
	GEODE_COMP_GD_VERSION=${GEODE_COMP_GD_VERSION}
	GEODE_GD_VERSION_STRING="${GEODE_GD_VERSION}"
)

if (WIN32)
	# This allows you to compile in debug mode
	# add_compile_definitions(_HAS_ITERATOR_DEBUGGING=0)
	add_definitions(-D_HAS_ITERATOR_DEBUGGING=0)
	target_compile_definitions(${PROJECT_NAME} INTERFACE _HAS_ITERATOR_DEBUGGING=0)

	target_link_libraries(${PROJECT_NAME} INTERFACE delayimp ws2_32)
	if (CMAKE_CXX_COMPILER_ID STREQUAL "Clang" AND
		CMAKE_CXX_COMPILER_FRONTEND_VARIANT STREQUAL "GNU")
		# target x86 on windows with clang
		target_compile_options(${PROJECT_NAME} INTERFACE --target=x86_64-pc-windows-msvc)
		target_link_options(${PROJECT_NAME} INTERFACE --target=x86_64-pc-windows-msvc)
		add_compile_options(--target=x86_64-pc-windows-msvc)
		add_link_options(--target=x86_64-pc-windows-msvc)
	endif()

	# When building debug/rwdi, lld defaults to 0 code elimination, preserving all functions in the binary
	# This is very rarely wanted, so force /OPT:REF to eliminate unused functions
	if (CMAKE_CXX_COMPILER_ID MATCHES "Clang")
		target_link_options(${PROJECT_NAME} INTERFACE "-Wl,/OPT:REF")
	endif()
endif()

if (CMAKE_CXX_COMPILER_ID STREQUAL "Clang")
	# force an error on a missing return type, as this is unfortunately a common mistake people make
	target_compile_options(${PROJECT_NAME} INTERFACE -Werror=return-type)
endif()

if (GEODE_NO_PUGIXML_HEADER)
	target_compile_definitions(${PROJECT_NAME} INTERFACE GEODE_NO_PUGIXML_HEADER=1)
endif()

# if (APPLE AND CMAKE_CXX_COMPILER_ID STREQUAL "Clang")
# 	set_property(TARGET ${PROJECT_NAME} PROPERTY LINKER_TYPE LLD)
# 	target_link_options(${PROJECT_NAME} INTERFACE -fuse-ld=lld)
# endif ()

# We do not support anything below SDK 23
if (ANDROID)
	string(REGEX MATCH "[0-9]+" ANDROID_PLATFORM_NUMBER "${ANDROID_PLATFORM}")
	if (ANDROID_PLATFORM_NUMBER LESS 23)
		message(FATAL_ERROR "Specified target Android SDK version is too low (${ANDROID_PLATFORM_NUMBER}), must be 23 or higher")
	endif()
endif()

CPMAddPackage("gh:geode-sdk/result#1668d22")
set(MAT_JSON_AS_INTERFACE ON)
set(MAT_JSON_BUILD_IMPL ${PROJECT_IS_TOP_LEVEL})
set(CRASHY_BUILD_IMPL ${PROJECT_IS_TOP_LEVEL})
set(CRASHY_BUILD_DISASM ON)
CPMAddPackage("gh:geode-sdk/json@4.1.0")
CPMAddPackage("gh:geode-sdk/crashy#289e6ab9")
CPMAddPackage("gh:geode-sdk/nontype_functional#6d1d08c")
CPMAddPackage("gh:fmtlib/fmt#12.2.0")

# allow overriding asp / arc versions
if (NOT DEFINED GEODE_ARC_VERSION)
	set(GEODE_ARC_VERSION "@1.6.6" CACHE STRING "")
endif()
if (NOT DEFINED GEODE_ASP_VERSION)
	set(GEODE_ASP_VERSION "@1.6.6" CACHE STRING "")
endif()

CPMAddPackage("gh:dankmeme01/asp2${GEODE_ASP_VERSION}")
# enable all arc features in geode, but let mods do it granularly
if (NOT PROJECT_IS_TOP_LEVEL AND NOT DEFINED ARC_FEATURE_FULL)
	set(ARC_FEATURE_FULL OFF CACHE BOOL "" FORCE)
endif()
CPMAddPackage("gh:dankmeme01/arc${GEODE_ARC_VERSION}")

# use unity for both arc and its dependencies,
# they're fairly small libs so it helps a lot with compile times
set_target_properties(asp PROPERTIES UNITY_BUILD ON UNITY_BUILD_BATCH_SIZE 64)
set_target_properties(arc PROPERTIES UNITY_BUILD ON UNITY_BUILD_BATCH_SIZE 64)
if (TARGET qsox)
	set_target_properties(qsox PROPERTIES UNITY_BUILD ON UNITY_BUILD_BATCH_SIZE 64)
endif()

target_compile_definitions(${PROJECT_NAME} INTERFACE MAT_JSON_DYNAMIC=1)

# this is needed for cross compilation on linux,
# since fmtlib will fail to compile otherwise
if (GEODE_DISABLE_FMT_CONSTEVAL)
	message(VERBOSE "Disabling FMT_CONSTEVAL")
	target_compile_definitions(fmt::fmt PUBLIC -DFMT_CONSTEVAL=)
endif()

# throw an error if the compiler is too old, for async we require Clang 19 and MSVC 19.44+
if (CMAKE_CXX_COMPILER_ID STREQUAL "Clang")
	if (CMAKE_CXX_COMPILER_VERSION VERSION_LESS "19.0")
		message(FATAL_ERROR "Clang version is too old, 19.0 or higher required. Please update your LLVM installation.")
	endif()
elseif (CMAKE_CXX_COMPILER_ID STREQUAL "MSVC")
	if (CMAKE_CXX_COMPILER_VERSION VERSION_LESS "19.44")
		message(FATAL_ERROR "MSVC version is too old, 19.44 or higher required. Please update your Visual Studio installation or install Visual Studio 2026.")
	endif()
endif()

# Tulip hook (hooking)
if (PROJECT_IS_TOP_LEVEL AND NOT GEODE_BUILDING_DOCS)
	set(TULIP_LINK_SOURCE ON)
endif()
set(CMAKE_WARN_DEPRECATED OFF CACHE BOOL "" FORCE)

# Allow users to have their own copy of TulipHook that can be overwritten with a CMake option.
# If the option is not provided, by default just clone TulipHook with CPM and use that
if (DEFINED ENV{GEODE_TULIPHOOK_REPO_PATH})
	set(temp $ENV{GEODE_TULIPHOOK_REPO_PATH})
	# this is so stupid i hate windows paths
	string(REPLACE "\\" "/" GEODE_TULIPHOOK_REPO_PATH ${temp})
endif()

if (DEFINED GEODE_TULIPHOOK_REPO_PATH)
	message(STATUS "Using ${GEODE_TULIPHOOK_REPO_PATH} for TulipHook")
	add_subdirectory(${GEODE_TULIPHOOK_REPO_PATH} ${GEODE_TULIPHOOK_REPO_PATH}/build)
else()
	CPMAddPackage("gh:geode-sdk/TulipHook@3.1.16")
endif()
set(CMAKE_WARN_DEPRECATED ON CACHE BOOL "" FORCE)

include(CheckCXXCompilerFlag)
check_cxx_compiler_flag(-Wno-everything SUPPORTS_W_NO_EVERYTHING)
if (SUPPORTS_W_NO_EVERYTHING)
	# Silence warnings from dependencies
	if (TARGET capstone)
		target_compile_options(capstone PRIVATE -Wno-everything)
	endif()
endif()

if (NOT GEODE_NO_ENTRY)
	target_sources(${PROJECT_NAME} INTERFACE ${CMAKE_CURRENT_SOURCE_DIR}/entry.cpp)
endif()

add_subdirectory(${GEODE_BINDINGS_REPO_PATH} ${CMAKE_BINARY_DIR}/bindings)

if (NOT GEODE_DISABLE_PRECOMPILED_HEADERS)
	target_precompile_headers(GeodeBindings INTERFACE
		"$<$<COMPILE_LANGUAGE:CXX>:${GEODE_LOADER_PATH}/include/Geode/Bindings.hpp>"
	)
endif()

if (GEODE_SET_TARGET_AS_SYSTEM)
	target_include_directories(GeodeBindings SYSTEM PUBLIC
		${GEODE_LOADER_PATH}/include
		${GEODE_LOADER_PATH}/include/Geode/cocos/include
		${GEODE_LOADER_PATH}/include/Geode/cocos/extensions
		${GEODE_LOADER_PATH}/include/Geode/fmod
	)
else()
	target_include_directories(GeodeBindings PUBLIC
		${GEODE_LOADER_PATH}/include
		${GEODE_LOADER_PATH}/include/Geode/cocos/include
		${GEODE_LOADER_PATH}/include/Geode/cocos/extensions
		${GEODE_LOADER_PATH}/include/Geode/fmod
	)
endif()
target_link_directories(GeodeBindings PUBLIC ${GEODE_LOADER_PATH}/include/link)
target_link_libraries(GeodeBindings PUBLIC fmt::fmt TulipHookInclude mat-json std23::nontype_functional GeodeResult asp arc crashy)
if (TARGET debase-rt)
  debase_depends(${PROJECT_NAME} GeodeBindings)
else()
  target_link_libraries(${PROJECT_NAME} INTERFACE GeodeBindings)
endif()

if (NOT EXISTS ${GEODE_BIN_PATH})
	file(MAKE_DIRECTORY ${GEODE_BIN_PATH})
endif()

if (NOT EXISTS ${GEODE_BIN_PATH}/${PROJECT_VERSION} AND EXISTS ${GEODE_BIN_PATH}/nightly/)
	set(GEODE_LINK_NIGHTLY 1)
endif()

if (${GEODE_LINK_NIGHTLY})
	set(GEODE_PLATFORM_BIN_PATH ${GEODE_BIN_PATH}/nightly/${GEODE_PLATFORM_BINARY})
else()
	set(GEODE_PLATFORM_BIN_PATH ${GEODE_BIN_PATH}/${PROJECT_VERSION}/${GEODE_PLATFORM_BINARY})
endif()

if (PROJECT_IS_TOP_LEVEL)
	add_subdirectory(loader)
	target_link_libraries(${PROJECT_NAME} INTERFACE geode-loader)
	if (SUPPORTS_W_NO_EVERYTHING)
		target_compile_options(geode-loader PRIVATE -Wno-inconsistent-missing-override)
	endif()
elseif (EXISTS ${GEODE_PLATFORM_BIN_PATH})
	target_link_libraries(${PROJECT_NAME} INTERFACE "${GEODE_PLATFORM_BIN_PATH}")
	if (NOT GEODE_DISABLE_PRECOMPILED_HEADERS)
		target_precompile_headers(${PROJECT_NAME} INTERFACE
			"$<$<COMPILE_LANGUAGE:CXX>:${GEODE_LOADER_PATH}/include/Geode/DefaultInclude.hpp>"
			"$<$<COMPILE_LANGUAGE:CXX>:${GEODE_LOADER_PATH}/include/Geode/Geode.hpp>"
			# please stop adding modify here its not here because it makes windows compilation take longer than geode 1.0 release date
		)
	endif()
else()
	message(FATAL_ERROR
		"No valid loader binary to link to! Install pre-built binaries with `geode sdk install-binaries`, "
		"or build Geode from source."
	)
endif()
