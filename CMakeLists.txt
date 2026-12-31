cmake_minimum_required(VERSION 3.21)

# Libraries come from vcpkg (manifest mode, see vcpkg.json). qpdf is required; without the WebP/AVIF encoders
# the app still builds and those two formats are hidden from the wheel.
if(NOT DEFINED VCPKG_TARGET_TRIPLET)
  set(VCPKG_TARGET_TRIPLET x64-windows-static CACHE STRING "")
endif()

project(FileTools VERSION 1.4.0 LANGUAGES CXX RC)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")

# Licences of everything linked into the exe. It travels inside it (resource 202) and with the installer.
set(FT_NOTICES "${CMAKE_BINARY_DIR}/THIRD-PARTY-NOTICES.txt")
function(ft_add_notice title file)
  file(READ "${file}" text)
  string(REPLACE "\r\n" "\n" text "${text}")
  file(APPEND "${FT_NOTICES}" "\n\n==== ${title} ====\n\n${text}")
endfunction()
file(WRITE "${FT_NOTICES}" "FileTools ${PROJECT_VERSION}\nhttps://github.com/FranciscoFdez05/FileTools\n")
ft_add_notice("FileTools" "${CMAKE_SOURCE_DIR}/LICENSE")
ft_add_notice("Fluent UI System Icons" "${CMAKE_SOURCE_DIR}/res/ICONS-LICENSE.txt")
ft_add_notice("U2-Net (u2netp)" "${CMAKE_SOURCE_DIR}/res/U2NET-LICENSE.txt")
file(GLOB FT_COPYRIGHTS "${VCPKG_INSTALLED_DIR}/${VCPKG_TARGET_TRIPLET}/share/*/copyright")
foreach(file IN LISTS FT_COPYRIGHTS)
  get_filename_component(port "${file}" DIRECTORY)
  get_filename_component(port "${port}" NAME)
  ft_add_notice("${port}" "${file}")
endforeach()
# plutovg's rasterizer comes from FreeType, whose licence asks for this credit.
file(APPEND "${FT_NOTICES}" "\n\n==== FreeType (in plutovg) ====\n\nPortions of this software are copyright © The FreeType Project (https://freetype.org). All rights reserved.\n")

add_executable(FileTools WIN32
  src/main.cpp
  src/common.cpp
  src/gfx.cpp
  src/image.cpp
  src/pdf.cpp
  src/pdfedit.cpp
  src/pdftext.cpp
  src/ocr.cpp
  src/zip.cpp
  src/docs.cpp
  src/media.cpp
  src/shellutil.cpp
  src/actions.cpp
  src/wheel.cpp
  src/floatshelf.cpp
  src/editor.cpp
  src/redact.cpp
  src/history.cpp
  src/update.cpp
  src/i18n.cpp
  src/bgremove.cpp
  src/vectorize.cpp
  src/svg.cpp
  src/svgtext.cpp
  src/capture.cpp
  src/launcher.cpp
  src/fileinfo.cpp
  src/infopanel.cpp
  src/glass.cpp
  src/qrcode.cpp
  src/fileserver.cpp
  src/sendpanel.cpp
  src/settingspanel.cpp
  res/FileTools.manifest
  res/FileTools.rc
)

set_source_files_properties(res/FileTools.rc PROPERTIES OBJECT_DEPENDS "${FT_NOTICES}")

# WINRT_NO_SOURCE_LOCATION keeps C++/WinRT from embedding absolute source paths in the exe.
target_compile_definitions(FileTools PRIVATE UNICODE _UNICODE NOMINMAX _WIN32_WINNT=0x0A00 WINRT_NO_SOURCE_LOCATION
  "FT_APP_VERSION=\"${PROJECT_VERSION}\"")
target_compile_options(FileTools PRIVATE /utf-8 /W3 /permissive- /bigobj /EHsc /MP)
target_link_libraries(FileTools PRIVATE
  windowscodecs gdiplus shlwapi shcore ole32 oleaut32 uuid propsys windowsapp comctl32 bcrypt dwmapi uxtheme d2d1 dwrite ws2_32 iphlpapi xmllite winhttp)

target_include_directories(FileTools PRIVATE "${CMAKE_BINARY_DIR}")  # the .rc embeds the notices

# PDF editing and text extraction.
find_package(qpdf CONFIG REQUIRED)
target_link_libraries(FileTools PRIVATE qpdf::libqpdf)
# The vcpkg package names its own dependencies (zlib, jpeg) without a folder.
target_link_directories(FileTools PRIVATE
  "${VCPKG_INSTALLED_DIR}/${VCPKG_TARGET_TRIPLET}/$<$<CONFIG:Debug>:debug/>lib")

find_package(WebP CONFIG QUIET)
if(WebP_FOUND)
  target_link_libraries(FileTools PRIVATE WebP::webp WebP::webpdecoder)
  target_compile_definitions(FileTools PRIVATE FT_HAVE_WEBP)
  message(STATUS "WebP: enabled")
endif()

find_package(libavif CONFIG QUIET)
if(libavif_FOUND)
  target_link_libraries(FileTools PRIVATE avif)
  target_compile_definitions(FileTools PRIVATE FT_HAVE_AVIF)
  message(STATUS "AVIF: enabled")
endif()

# Without lunasvg, SVG falls back to Direct2D, which lacks <pattern>, <mask>, <marker> and <style>.
find_package(lunasvg CONFIG QUIET)
if(lunasvg_FOUND)
  target_link_libraries(FileTools PRIVATE lunasvg::lunasvg)
  target_compile_definitions(FileTools PRIVATE FT_HAVE_LUNASVG)
  message(STATUS "lunasvg: enabled")
endif()
