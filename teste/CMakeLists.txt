# Testes unitários isolados das classes do firmware (Alarm, Block, Battery, Ignition).
#
# Como rodar após qualquer alteração:
#   cmake -S teste -B teste/build
#   cmake --build teste/build
#   ctest --test-dir teste/build --output-on-failure -V
cmake_minimum_required(VERSION 3.16)
project(str_testes_unitarios CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

set(RAIZ ${CMAKE_CURRENT_SOURCE_DIR}/..)

add_executable(teste_classes
  teste_classes.cpp
  ${RAIZ}/sensors/alarm.cpp
  ${RAIZ}/sensors/battery.cpp
  ${RAIZ}/sensors/ignition.cpp
  ${RAIZ}/sim/nucleo/block_host.cpp
)

target_include_directories(teste_classes PRIVATE
  ${RAIZ}/include
  ${RAIZ}/sim/testes
)

if(MSVC)
  target_compile_options(teste_classes PRIVATE /W4 /utf-8)
else()
  target_compile_options(teste_classes PRIVATE -Wall -Wextra)
endif()

enable_testing()
add_test(NAME classes_firmware COMMAND teste_classes)
