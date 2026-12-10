# Build Hands On 4 with the Geant4 installation loaded in your environment.
cmake_minimum_required(VERSION 3.16...3.27)
project(G4tut LANGUAGES CXX)

option(WITH_GEANT4_UIVIS "Link available Geant4 UI and visualization drivers" ON)
if(WITH_GEANT4_UIVIS)
  find_package(Geant4 REQUIRED ui_all vis_all)
else()
  find_package(Geant4 REQUIRED)
endif()

file(GLOB sources ${PROJECT_SOURCE_DIR}/src/*.cc)
file(GLOB headers ${PROJECT_SOURCE_DIR}/include/*.hh)
add_executable(G4tut tutorial.cc ${sources} ${headers})
target_include_directories(G4tut PRIVATE include)
target_link_libraries(G4tut PRIVATE ${Geant4_LIBRARIES})

# Run from the build directory, where these macros and GUI assets are copied.
set(tutorial_scripts
  icons.mac
  gui.mac
  run.png
  init.mac
  init_vis.mac
  run1.mac
  smoke.mac
  run2.mac
  plot.C
  plot_histofiles.py
  plot_histogram.m
  merge_ntuples.py
  vis.mac
)
foreach(script ${tutorial_scripts})
  configure_file(${PROJECT_SOURCE_DIR}/${script} ${PROJECT_BINARY_DIR}/${script} COPYONLY)
endforeach()

install(TARGETS G4tut DESTINATION bin)
install(FILES ${tutorial_scripts} DESTINATION share/G4tut)
