# The renderer owns its SDL2 compatibility context separately from Qt/SDL3.
add_executable(phosphene-player Pur3VM.cpp)
set_target_properties(phosphene-player PROPERTIES AUTOMOC OFF
    RUNTIME_OUTPUT_DIRECTORY "${CMAKE_CURRENT_BINARY_DIR}/player")
target_compile_features(phosphene-player PRIVATE cxx_std_20)
target_compile_definitions(phosphene-player PRIVATE PUR3_GL FIRST_LIGHT ANY_SCENE)
target_link_libraries(phosphene-player PRIVATE -l:libSDL2-2.0.so.0 -l:libEGL.so.1 -l:libGL.so.1 ${CMAKE_DL_LIBS})
add_dependencies(skreensaver phosphene-player)
target_compile_definitions(skreensaver PRIVATE SKREENSAVER_PHOSPHENE=1)
set(runtime "${CMAKE_INSTALL_BINDIR}/skreensaver-phosphene")
install(TARGETS phosphene-player RUNTIME DESTINATION "${runtime}")
file(GLOB resources RELATIVE "${CMAKE_CURRENT_SOURCE_DIR}" CONFIGURE_DEPENDS
     "*.frag" "*.vert" "R4-assets/*" "*.tsv" "*.t2n3v3")
foreach(resource IN LISTS resources)
    configure_file("${resource}" "player/${resource}" COPYONLY)
    get_filename_component(subdir "${resource}" DIRECTORY)
    install(FILES "${resource}" DESTINATION "${runtime}/${subdir}")
endforeach()
