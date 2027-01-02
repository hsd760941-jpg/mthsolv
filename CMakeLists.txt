# Configure with [fxsdk build-cg], which provides the toolchain file and
# module path of the fxSDK for the Casio fx-CG50.
cmake_minimum_required(VERSION 3.15)
project(MTHSOLV C)

include(GenerateG3A)
include(Fxconv)
find_package(Gint 2.9 REQUIRED)

set(SOURCES
    src/main.c
    src/utf8.c
    src/arabic.c
    src/render.c
    src/numfmt.c
    src/math_solver.c
    src/trig_simp.c
    src/cards.c
    src/defs.c
    src/calc_launcher.c
)

set(ASSETS_cg
    assets-cg/cards/ch1_intervals_cheat.png
    assets-cg/cards/ch1_parent_funcs.png
    assets-cg/cards/ch1_rules.png
    assets-cg/cards/ch1_graphs_shapes.png
    assets-cg/cards/ch1_disc_extremes.png
    assets-cg/cards/ch2_exp_log.png
    assets-cg/cards/ch3_identities1.png
    assets-cg/cards/ch3_identities2.png
    assets-cg/cards/ch4_parabola.png
)

fxconv_declare_assets(${ASSETS_cg} WITH_METADATA)

add_executable(mthsolv ${SOURCES} ${ASSETS_cg})

target_include_directories(mthsolv PRIVATE src)
target_compile_options(mthsolv PRIVATE -std=c11 -Wall -Wextra -Os -Wstack-usage=512 -Werror -fstack-usage)
target_link_libraries(mthsolv Gint::Gint m)

if("${FXSDK_PLATFORM_LONG}" STREQUAL "fxCG50")
    generate_g3a(
        TARGET mthsolv
        OUTPUT "MTHSOLV.g3a"
        NAME "MTHSOLV"
        ICONS assets-cg/icon-uns.png assets-cg/icon-sel.png
    )
else()
    message(FATAL_ERROR "This project targets fx-CG50. Build with: fxsdk build-cg")
endif()
