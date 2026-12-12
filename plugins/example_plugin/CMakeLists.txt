# Modèle de plugin : copiez ce dossier pour créer le vôtre.
add_library(example_plugin MODULE ExamplePlugin.cpp ExamplePlugin.h plugin.json)
target_link_libraries(example_plugin PRIVATE promedia_core Qt6::Core Qt6::Gui)
set_target_properties(example_plugin PROPERTIES
  PREFIX ""
  LIBRARY_OUTPUT_DIRECTORY "$<TARGET_FILE_DIR:promedia_studio>/plugins"
  RUNTIME_OUTPUT_DIRECTORY "$<TARGET_FILE_DIR:promedia_studio>/plugins"
  INSTALL_RPATH "$ORIGIN/../../lib")
add_dependencies(example_plugin promedia_studio)
install(TARGETS example_plugin LIBRARY DESTINATION bin/plugins RUNTIME DESTINATION bin/plugins)
