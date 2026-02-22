cmake_minimum_required(VERSION 3.10)
project(JeuDeLaVie)

# Version du projet
set(JeuDeLaVie_VERSION 1.0.0)

# Standard C
set(CMAKE_C_STANDARD 11)
set(CMAKE_C_STANDARD_REQUIRED ON)

# Dossiers sources et include
set(SOURCE_DIR ${CMAKE_CURRENT_SOURCE_DIR}/src)
set(INCLUDE_DIR ${CMAKE_CURRENT_SOURCE_DIR}/include)

# Fichiers sources
file(GLOB SOURCES "${SOURCE_DIR}/*.c")

# Exécutable
add_executable(jeu_de_la_vie ${SOURCES})

# Inclusion des headers
target_include_directories(jeu_de_la_vie PUBLIC ${INCLUDE_DIR})

# Recherche de SDL2
find_package(SDL2 REQUIRED)

# Liaison avec SDL2
target_link_libraries(jeu_de_la_vie SDL2)
