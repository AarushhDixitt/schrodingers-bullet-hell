# How the game is built. All of the game except main.cpp goes into one library, so that the tests can use it too.
#   Android: ./build.sh android      Browser: ./build.sh web
#   Mac: ./build.sh mac
#   Windows (Visual Studio 2022): build.bat      Linux: ./build.sh      Windows .exe from Linux: ./build.sh windows
# The zip and the installer: build.bat release, or ./build.sh windows release
cmake_minimum_required(VERSION 3.22)
set(CMAKE_OSX_DEPLOYMENT_TARGET 11.0 CACHE STRING "the oldest macOS the game runs on")
set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>") # Visual Studio: nothing extra has to be installed
project(SchrodingersBulletHell VERSION 2.3.0 LANGUAGES C CXX)
set(NUMBER ${PROJECT_VERSION_MAJOR}.${PROJECT_VERSION_MINOR}) # what players see. The third number is for updates that only fix something: 2.0.1
if(PROJECT_VERSION_PATCH)
  string(APPEND NUMBER .${PROJECT_VERSION_PATCH})
endif()
if(APPLE)
  enable_language(OBJCXX) # C++ that can also talk to macOS (src/sound/speech.mm)
endif()
set(EDITION Tachyon)  # the edition's name: change it here, and the program, the installer and the zip all follow
set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
if(NOT CMAKE_BUILD_TYPE AND NOT CMAKE_CONFIGURATION_TYPES)
  set(CMAKE_BUILD_TYPE Release)
endif()

# SDL opens the window and talks to keyboard, controller, touch screen and speakers. SDL_DIR: a folder where it is
# already built. Without one, it is downloaded and built along.
if(SDL_DIR)
  add_library(sdl STATIC IMPORTED)
  set_target_properties(sdl PROPERTIES IMPORTED_LOCATION "${SDL_DIR}/lib/libSDL3.a" INTERFACE_INCLUDE_DIRECTORIES "${SDL_DIR}/include")
  if(EMSCRIPTEN)
    # nothing else: the browser is the system
  elseif(WIN32)
    set_property(TARGET sdl PROPERTY INTERFACE_LINK_LIBRARIES user32 gdi32 ole32 winmm imm32 ole32 oleaut32 version uuid advapi32 setupapi shell32)
  else()
    set_property(TARGET sdl PROPERTY INTERFACE_LINK_LIBRARIES m pthread dl)
  endif()
else()
  include(FetchContent)
  set(SDL_STATIC ON CACHE BOOL "" FORCE)
  set(SDL_SHARED OFF CACHE BOOL "" FORCE)
  set(SDL_TESTS OFF CACHE BOOL "" FORCE)
  FetchContent_Declare(SDL3 URL https://github.com/libsdl-org/SDL/releases/download/release-3.4.22/SDL3-3.4.22.tar.gz)
  FetchContent_MakeAvailable(SDL3)
  add_library(sdl ALIAS SDL3-static)
endif()

file(GLOB_RECURSE SOURCES CONFIGURE_DEPENDS src/*.cpp)
list(REMOVE_ITEM SOURCES ${CMAKE_SOURCE_DIR}/src/main.cpp ${CMAKE_SOURCE_DIR}/src/web/far.cpp ${CMAKE_SOURCE_DIR}/src/web/near.cpp)
if(EMSCRIPTEN) # there the sound is a program of its own (src/web/orders.h)
  set(SOUND_SOURCES)
  foreach(f mixer orchestra player reverb score)
    list(REMOVE_ITEM SOURCES ${CMAKE_SOURCE_DIR}/src/sound/${f}.cpp)
    list(APPEND SOUND_SOURCES src/sound/${f}.cpp)
  endforeach()
endif()
add_library(game STATIC ${SOURCES})
target_include_directories(game PUBLIC src)
target_include_directories(game SYSTEM PRIVATE libs)
target_link_libraries(game PUBLIC sdl)
set_property(SOURCE src/core/version.cpp PROPERTY COMPILE_DEFINITIONS "SBH_VERSION=\"${NUMBER}\";SBH_EDITION=\"${EDITION}\"") # the only place with the number is the project line above
if(MINGW)
  target_link_options(game PUBLIC -static) # nothing but the .exe itself has to be installed
endif()
if(MSVC)
  target_compile_options(game PUBLIC /utf-8 /W3 /permissive- /fp:precise)
else()
  target_compile_options(game PUBLIC -Wall -Wextra -Wno-misleading-indentation -Wno-missing-field-initializers -ffp-contract=off)
endif()

if(ANDROID) # a phone has no programs, only a library that the Java half loads (android/java). No launcher and no installer either: Android does both
  add_library(main SHARED src/main.cpp)
  target_link_libraries(main PRIVATE game log)
  target_link_options(main PRIVATE -Wl,-u,JNI_OnLoad -Wl,-z,max-page-size=16384 -Wl,--gc-sections) # JNI_OnLoad: where Java finds SDL; without a mention it would be left out
  return()
endif()

if(EMSCRIPTEN) # a browser gets game.js and game.wasm, sound.js and sound.wasm, each with its part of the data folder inside; the page around them is tools/web/page.html
  target_compile_options(game PUBLIC -msimd128) # four numbers at once; Safari can do it since 16.4
  target_link_options(game PUBLIC -sALLOW_MEMORY_GROWTH=1 -sMAXIMUM_MEMORY=1gb)
  add_executable(web src/main.cpp src/web/far.cpp)
  set_target_properties(web PROPERTIES OUTPUT_NAME game)
  target_link_libraries(web PRIVATE game idbfs.js)
  file(GLOB_RECURSE PACKED CONFIGURE_DEPENDS ${CMAKE_SOURCE_DIR}/data/*) # so that a changed text or picture is noticed, too
  set_target_properties(web PROPERTIES LINK_DEPENDS "${PACKED}")
  target_link_options(web PRIVATE -sMIN_WEBGL_VERSION=2 -sMAX_WEBGL_VERSION=2 -sGL_ENABLE_GET_PROC_ADDRESS=1 -sINITIAL_MEMORY=128mb -sSTACK_SIZE=4mb -sENVIRONMENT=web -sINVOKE_RUN=0 -sEXPORTED_FUNCTIONS=_main,_malloc,_free
    -sEXPORTED_RUNTIME_METHODS=callMain,FS,IDBFS,addRunDependency,removeRunDependency "SHELL:--embed-file ${CMAKE_SOURCE_DIR}/data@/data" "SHELL:--exclude-file *.mp3" "SHELL:--exclude-file *scores*")
  add_executable(sound src/web/near.cpp ${SOUND_SOURCES})
  target_link_libraries(sound PRIVATE game)
  target_include_directories(sound SYSTEM PRIVATE libs)
  target_link_options(sound PRIVATE --no-entry -sENVIRONMENT=worker -sINITIAL_MEMORY=64mb -sFORCE_FILESYSTEM=1 -sEXPORTED_FUNCTIONS=_malloc,_free "SHELL:--embed-file ${CMAKE_SOURCE_DIR}/data/sound@/data/sound" --pre-js ${CMAKE_SOURCE_DIR}/tools/web/stamp.js --post-js ${CMAKE_SOURCE_DIR}/tools/web/worker.js -sDEFAULT_LIBRARY_FUNCS_TO_INCLUDE=$stringToNewUTF8)
  set_target_properties(sound PROPERTIES LINK_DEPENDS "${CMAKE_SOURCE_DIR}/tools/web/worker.js;${CMAKE_SOURCE_DIR}/tools/web/stamp.js;${PACKED}")
  return()
endif()

add_executable(SchrodingersBulletHell WIN32 MACOSX_BUNDLE src/main.cpp)
target_link_libraries(SchrodingersBulletHell PRIVATE game)
if(APPLE) # an app is a folder: the program, its description (mac/Info.plist.in), the icon and the data folder. tools/mac/build.sh packs it
  target_sources(game PRIVATE src/sound/speech.mm)
  set_property(SOURCE src/sound/speech.mm PROPERTY COMPILE_OPTIONS -fobjc-arc)
  target_link_libraries(game PUBLIC "-framework AVFoundation" "-framework Foundation")
  set_target_properties(SchrodingersBulletHell PROPERTIES MACOSX_BUNDLE_INFO_PLIST ${CMAKE_SOURCE_DIR}/mac/Info.plist.in)
  set(resources $<TARGET_BUNDLE_CONTENT_DIR:SchrodingersBulletHell>/Resources)
  add_custom_command(TARGET SchrodingersBulletHell POST_BUILD COMMAND ${CMAKE_COMMAND} -E make_directory ${resources}
    COMMAND ${CMAKE_COMMAND} -E copy ${CMAKE_SOURCE_DIR}/mac/game.icns ${resources} COMMAND ${CMAKE_COMMAND} -E copy_directory ${CMAKE_SOURCE_DIR}/data ${resources}/data VERBATIM)
endif()

# The launcher: a second, small program that uses the game's page engine. Its pages and pictures, and those fonts it needs, go beside it
set(SHELF launcher/shelf.cpp launcher/saves.cpp launcher/copies.cpp launcher/net.cpp launcher/sum.cpp launcher/tasks.cpp installer/archive.cpp)
add_executable(Launcher WIN32 MACOSX_BUNDLE launcher/main.cpp launcher/front.cpp launcher/cat.cpp launcher/system.cpp ${SHELF})
target_link_libraries(Launcher PRIVATE game)
target_include_directories(Launcher PRIVATE ${CMAKE_SOURCE_DIR})
set(LAUNCHER_PLACE $<TARGET_FILE_DIR:Launcher>)
if(APPLE) # an app of its own, and the only thing a player downloads: it brings the game
  target_sources(Launcher PRIVATE launcher/mac.mm)
  set_property(SOURCE launcher/mac.mm PROPERTY COMPILE_OPTIONS -fobjc-arc)
  target_link_libraries(Launcher PRIVATE "-framework Cocoa")
  set_target_properties(Launcher PROPERTIES MACOSX_BUNDLE_INFO_PLIST ${CMAKE_SOURCE_DIR}/mac/Launcher.plist.in)
  set(LAUNCHER_PLACE $<TARGET_BUNDLE_CONTENT_DIR:Launcher>/Resources)
endif()
option(SBH_PRETEND_MAC "Linux only: the launcher behaves as on a Mac, for trying that out without one (tools/mac/pretend.sh)" OFF)
if(SBH_PRETEND_MAC)
  target_compile_definitions(Launcher PRIVATE SBH_PRETEND_MAC)
endif()
set(LAUNCHER_FONTS text text-italic text-bold text-bolditalic math mono-400 mono-700 title-700 title-900 hand-bold) # the installer takes its fonts from here as well
set(LAUNCHER_FONT_FILES)
foreach(f ${LAUNCHER_FONTS})
  list(APPEND LAUNCHER_FONT_FILES ${CMAKE_SOURCE_DIR}/data/fonts/${f}.font)
endforeach()
foreach(f stix martian playfair caveat)
  list(APPEND LAUNCHER_FONT_FILES ${CMAKE_SOURCE_DIR}/data/fonts/licence-${f}.txt)
endforeach()
add_custom_target(launcher-data ALL COMMAND ${CMAKE_COMMAND} -E copy_directory ${CMAKE_SOURCE_DIR}/launcher/data ${LAUNCHER_PLACE}/launcher
  COMMAND ${CMAKE_COMMAND} -E make_directory ${LAUNCHER_PLACE}/launcher/fonts COMMAND ${CMAKE_COMMAND} -E copy_if_different ${LAUNCHER_FONT_FILES} ${LAUNCHER_PLACE}/launcher/fonts VERBATIM)
if(APPLE)
  add_custom_command(TARGET launcher-data POST_BUILD COMMAND ${CMAKE_COMMAND} -E copy ${CMAKE_SOURCE_DIR}/mac/game.icns ${LAUNCHER_PLACE} VERBATIM)
endif()
add_dependencies(Launcher launcher-data)

# ----- Windows: icons, the installer, and the two files that go to the players -----
if(WIN32)
  enable_language(RC)
  add_executable(setup EXCLUDE_FROM_ALL WIN32 installer/setup.cpp installer/work.cpp installer/archive.cpp installer/setup.rc launcher/shelf.cpp launcher/net.cpp launcher/sum.cpp launcher/tasks.cpp src/core/json.cpp src/core/version.cpp
    src/draw/canvas.cpp src/draw/soft.cpp src/draw/raster.cpp src/draw/image.cpp src/draw/font.cpp src/draw/path.cpp src/core/text.cpp) # it draws with the game's own painter, but doesn't need the rest
  target_sources(SchrodingersBulletHell PRIVATE installer/game.rc)
  target_sources(Launcher PRIVATE launcher/launcher.rc)
  target_link_libraries(Launcher PRIVATE winhttp dwmapi)
  target_include_directories(setup PRIVATE ${CMAKE_SOURCE_DIR} src)
  target_link_libraries(setup PRIVATE gdi32 ole32 shell32 uuid advapi32 winhttp)
  target_compile_definitions(setup PRIVATE UNICODE _UNICODE NOMINMAX SBH_VERSION="${NUMBER}" SBH_EDITION="${EDITION}")
  set_property(SOURCE installer/game.rc installer/setup.rc launcher/launcher.rc PROPERTY COMPILE_DEFINITIONS "SBH_NUMBERS=${PROJECT_VERSION_MAJOR},${PROJECT_VERSION_MINOR},${PROJECT_VERSION_PATCH},0;SBH_SHORT=${NUMBER}")
  if(MINGW)
    target_compile_options(setup PRIVATE -Wall -Wextra -Wno-misleading-indentation -Wno-missing-field-initializers -ffunction-sections)
    target_link_options(setup PRIVATE -static -municode -Wl,--gc-sections)
  elseif(MSVC)
    target_compile_options(setup PRIVATE /utf-8 /permissive-)
    target_link_options(setup PRIVATE /MANIFEST:NO) # setup.rc has its own
  endif()
  add_custom_target(release DEPENDS SchrodingersBulletHell Launcher setup VERBATIM
    COMMAND ${CMAKE_COMMAND} -DEXE=$<TARGET_FILE:SchrodingersBulletHell> -DLAUNCHER=$<TARGET_FILE:Launcher> -DSETUP=$<TARGET_FILE:setup> -DSOURCE=${CMAKE_SOURCE_DIR} -DWORK=${CMAKE_BINARY_DIR} -DEDITION=${EDITION} -DVERSION=${NUMBER} -DSTRIP=${CMAKE_STRIP} -P ${CMAKE_SOURCE_DIR}/tools/cmake/release.cmake)
endif()

file(GLOB TESTS CONFIGURE_DEPENDS tests/*.cpp)
foreach(t ${TESTS})
  get_filename_component(n ${t} NAME_WE)
  add_executable(test-${n} EXCLUDE_FROM_ALL ${t})
  target_link_libraries(test-${n} PRIVATE game)
endforeach()
target_sources(test-launcher PRIVATE ${SHELF})
target_include_directories(test-launcher PRIVATE ${CMAKE_SOURCE_DIR})
if(WIN32)
  target_link_libraries(test-launcher PRIVATE winhttp)
endif()

# The icon is inside the .rc files, where the build tool can't see it. This way a new icon is noticed
set_source_files_properties(installer/game.rc installer/setup.rc launcher/launcher.rc PROPERTIES OBJECT_DEPENDS ${CMAKE_CURRENT_SOURCE_DIR}/installer/game.ico)
