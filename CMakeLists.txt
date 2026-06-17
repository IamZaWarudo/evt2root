cmake_minimum_required(VERSION 3.13)

project(evt2root LANGUAGES CXX)

find_package(ROOT REQUIRED COMPONENTS RIO Tree)

set(CMAKE_CXX_STANDARD ${ROOT_CXX_STANDARD})
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

include_directories(
  ${CMAKE_SOURCE_DIR}/include
  ${ROOT_INCLUDE_DIRS}
)

root_generate_dictionary(G__Evt2RootDict
  RootTreeWriterTypes.h
  LINKDEF Linkdef.h
)

add_executable(evt2root
  src/main.cxx
  src/RootTreeWriter.cxx
  src/EvtReader.cxx
  src/DetectorMap.cxx
  G__Evt2RootDict.cxx
)

target_include_directories(evt2root PRIVATE
  ${CMAKE_SOURCE_DIR}/include
  ${ROOT_INCLUDE_DIRS}
)

target_link_libraries(evt2root PRIVATE
  ${ROOT_LIBRARIES}
)
