# --- Bibliothèque cœur : modèle, sources, filtres, audio, sortie ffmpeg, plugins ---
file(GLOB_RECURSE CORE_SOURCES CONFIGURE_DEPENDS
  core/*.cpp core/*.h sources/*.cpp sources/*.h filters/*.cpp filters/*.h
  audio/*.cpp audio/*.h output/*.cpp output/*.h plugin/*.cpp plugin/*.h)

add_library(promedia_core SHARED ${CORE_SOURCES})
target_include_directories(promedia_core PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})
target_link_libraries(promedia_core PUBLIC Qt6::Core Qt6::Gui Qt6::Multimedia Qt6::Network)
target_compile_definitions(promedia_core PRIVATE PROMEDIA_CORE_LIBRARY)
if(MSVC)
  target_compile_options(promedia_core PUBLIC /utf-8)   # accents corrects dans l'interface
endif()
set_target_properties(promedia_core PROPERTIES INSTALL_RPATH "$ORIGIN")

# --- Application (interface Qt Widgets) ---
file(GLOB_RECURSE APP_SOURCES CONFIGURE_DEPENDS ui/*.cpp ui/*.h)
set(APP_RESOURCES resources/resources.qrc)
if(WIN32)
  list(APPEND APP_RESOURCES resources/promedia.rc)   # icône du .exe + informations de version
endif()
add_executable(promedia_studio main.cpp ${APP_SOURCES} ${APP_RESOURCES})
target_link_libraries(promedia_studio PRIVATE promedia_core Qt6::Widgets)
target_compile_definitions(promedia_studio PRIVATE PROMEDIA_VERSION="0.2.0")
set_target_properties(promedia_studio PROPERTIES
  OUTPUT_NAME "ProMediaStudio" AUTORCC ON WIN32_EXECUTABLE ON MACOSX_BUNDLE ON
  INSTALL_RPATH "$ORIGIN/../lib")

install(TARGETS promedia_studio promedia_core
  RUNTIME DESTINATION bin LIBRARY DESTINATION lib BUNDLE DESTINATION .)
