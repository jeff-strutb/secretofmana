# What a network game needs of every build (src/net/names.h): the same sums on every machine, and in the program what lies where, by name.
set(net_options -g -gdwarf-4 -ffp-contract=off)
set(net_tools ${CMAKE_CURRENT_LIST_DIR}/../tools)
find_program(NET_PYTHON NAMES python3 python)
if(CMAKE_HOST_APPLE)
    find_program(NET_DWARFDUMP NAMES dwarfdump)
else()
    find_program(NET_DWARFDUMP NAMES llvm-dwarfdump HINTS ${CMAKE_C_COMPILER}/.. ENV PATH)
endif()

# A program built without the tools plays network games with its own kind alone.
function(net_names program)
    if(NET_PYTHON AND NET_DWARFDUMP)
        add_custom_command(TARGET ${program} POST_BUILD VERBATIM
                           COMMAND ${NET_PYTHON} ${net_tools}/net_names.py --dwarfdump ${NET_DWARFDUMP} $<TARGET_FILE:${program}>)
    else()
        message(STATUS "No Python or llvm-dwarfdump: network games only between copies of this very program")
    endif()
endfunction()
