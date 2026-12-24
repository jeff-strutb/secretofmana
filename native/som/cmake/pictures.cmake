# The painting of the title (src/video/painting.h) goes into the program itself, so that no package has a file more. Empty: the title shows
# the cartridge's own picture, as for a comparison with the original.
set(SOM_TITLE_PAINTING ${CMAKE_CURRENT_LIST_DIR}/../pictures/title.jpg CACHE FILEPATH "a baseline JPEG of 16:9, or empty")

function(title_painting program)
    set(bytes "")
    if(SOM_TITLE_PAINTING)
        set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS ${SOM_TITLE_PAINTING})
        file(READ ${SOM_TITLE_PAINTING} bytes HEX)
        string(REGEX REPLACE "(..)" "0x\\1," bytes "${bytes}")
    endif()
    set(made ${CMAKE_CURRENT_BINARY_DIR}/title_painting.c)
    file(CONFIGURE OUTPUT ${made} CONTENT "const unsigned char title_painting[] = { @bytes@ 0 };\nconst unsigned title_painting_bytes = sizeof title_painting - 1;\n" @ONLY)
    target_sources(${program} PRIVATE ${made})
endfunction()
