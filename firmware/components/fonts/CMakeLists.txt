# Lean hi-res (Hack) UI font slots (11, 14, 16, 18) for PocketScribe.
# Editor body & headings use Lexend Deca and Montserrat; Hack provides
# fixed-width chrome/overlay/passkey glyphs (and Latin/Cyrillic/Hebrew
# fallbacks). Multi-script CJK/Indic/Tamil/HarfBuzz/lowres fonts were
# pruned in RD-023 (see docs/ARCHITECTURE.md for upstream provenance).
set(gen_dir "${CMAKE_CURRENT_BINARY_DIR}/gen")
file(MAKE_DIRECTORY "${gen_dir}")
set(font_slots_hack)
if(CONFIG_DRAFTLING_FONT_SIZES_HIRES)
    set(font_slots_py "${CMAKE_CURRENT_SOURCE_DIR}/tools/font_slots.py")
    set(font_slots_args --hires "${CONFIG_DRAFTLING_FONT_SIZES_HIRES}"
                        --lowres "${CONFIG_DRAFTLING_FONT_SIZES_LOWRES}")
    execute_process(
        COMMAND ${PYTHON} "${font_slots_py}" ${font_slots_args}
                --header "${gen_dir}/font_slots.h" --print hires
        OUTPUT_VARIABLE out OUTPUT_STRIP_TRAILING_WHITESPACE
        RESULT_VARIABLE rc)
    if(NOT rc EQUAL 0)
        message(FATAL_ERROR "font_slots.py failed (${rc})")
    endif()
    separate_arguments(out)
    set(font_slots_hack ${out})
    set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS "${font_slots_py}")
endif()

set(srcs)
if(CONFIG_DRAFTLING_DISPLAY_HIDPI)
    list(APPEND srcs "hires.c")
    foreach(n ${font_slots_hack})
        list(APPEND srcs "hires_${n}.c")
        if(CONFIG_KB_LAYOUT_ENABLE_UA)
            list(APPEND srcs "hires_cyrillic_${n}.c")
        endif()
        if(CONFIG_KB_LAYOUT_ENABLE_HE)
            list(APPEND srcs "hires_hebrew_${n}.c")
        endif()
        if(CONFIG_DRAFTLING_HAS_LATIN_EXT_X)
            list(APPEND srcs "hires_latinx_${n}.c")
        endif()
        if(CONFIG_DRAFTLING_HAS_LATIN_EXT_A)
            list(APPEND srcs "hires_latina_${n}.c")
        endif()
    endforeach()
endif()

idf_component_register(
    SRCS ${srcs}
    INCLUDE_DIRS "include" "${gen_dir}"
    PRIV_REQUIRES lvgl__lvgl kb_layout
)
