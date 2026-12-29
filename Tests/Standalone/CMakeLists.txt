cmake_minimum_required(VERSION 3.20)
project(PRSimCoreTests CXX)
set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
if(NOT CMAKE_BUILD_TYPE)
  set(CMAKE_BUILD_TYPE RelWithDebInfo)
endif()
option(PR_SANITIZE "ASan + UBSan" OFF)

set(CORE ${CMAKE_CURRENT_SOURCE_DIR}/../../Source/PRSimCore)
file(GLOB CORE_SRC CONFIGURE_DEPENDS ${CORE}/Private/*.cpp)
list(FILTER CORE_SRC EXCLUDE REGEX "PRSimCoreModule\\.cpp$")
find_package(Threads REQUIRED)
add_library(PRSimCore STATIC ${CORE_SRC})
target_include_directories(PRSimCore PUBLIC ${CORE}/Public)
if(MSVC)
  target_compile_options(PRSimCore PUBLIC /W4 /WX)
else()
  target_compile_options(PRSimCore PUBLIC -Wall -Wextra -Wshadow -Werror)
endif()
if(PR_SANITIZE)
  target_compile_options(PRSimCore PUBLIC -fsanitize=address,undefined -fno-sanitize-recover=all)
  target_link_options(PRSimCore PUBLIC -fsanitize=address,undefined)
endif()

# Kompilasi ulang inti dengan makro ekspor seperti di build editor Unreal; cukup sampai berkas objek.
add_library(PRSimCoreAsModule OBJECT ${CORE_SRC})
target_include_directories(PRSimCoreAsModule PRIVATE ${CORE}/Public ${CMAKE_CURRENT_SOURCE_DIR}/UnrealStub)
target_compile_definitions(PRSimCoreAsModule PRIVATE PRSIMCORE_API=DLLEXPORT)

file(GLOB TEST_SRC CONFIGURE_DEPENDS ${CMAKE_CURRENT_SOURCE_DIR}/*.cpp)
add_executable(pr_tests ${TEST_SRC})
target_link_libraries(pr_tests PRIVATE PRSimCore)
enable_testing()
# Dipecah per berkas agar ctest -j menjalankannya paralel.
foreach(Shard Quat_ Rumah_ Angkat_ Posisi_ Gerak_ Keseimbangan_ Batas_ Pemulihan_ Turunkan_ Benturan_ Licin_ Stamina_ Tersangkut_ Input_ Determinisme_
              Interior_ Nenek_ Level_ Director_ Skor_ Match_Bot Match_Tim Match_Pemain Match_Pemimpin Match_Peg Match_Per Match_Aba Match_Rumah Match_Tiga Match_Menyeret
              WebMath_ Rekaman_ Net_ NetEmpat NetDelapan NetBuruk NetPutus Sesi_
              Tubuh_ Raut_ Suara_ Musik_ Tutorial_
              Roboh_Ber Roboh_Me Roboh_Mi Roboh_D Roboh_T Cuaca_Sel Cuaca_P Cuaca_H Cuaca_T Cuaca_A Cuaca_Sem Cuaca_Sam Dunia_S Dunia_G Dunia_P Dunia_Ti Dunia_R Dunia_Ta Dunia_Y Dunia_O Dunia_B Dunia_M Lumpur_Bot Lumpur_Lereng Lumpur_Akar Lumpur_K Lumpur_S Balap_ Kemajuan_ Harian_
              Aturan_Tiap Aturan_S Aturan_K Aturan_H Aturan_L Rute_Kode Rute_Bentuk Rute_Bot Rute_Jeda Rute_Rumah Rute_Snap Rute_Makin Rute_Hadiah)
  add_test(NAME ${Shard} COMMAND pr_tests ${Shard})
endforeach()

add_executable(pr_playtest ${CMAKE_CURRENT_SOURCE_DIR}/../Playtest/Playtest.cpp)
target_link_libraries(pr_playtest PRIVATE PRSimCore Threads::Threads)
add_executable(pr_render_audio ${CMAKE_CURRENT_SOURCE_DIR}/../Playtest/RenderAudio.cpp)
target_link_libraries(pr_render_audio PRIVATE PRSimCore)
