cmake_minimum_required(VERSION 3.20)

##
# pdmath_configure_file.cmake
#
# Module wrapping the CMake configure_file() command for use in script mode.
#
# This facilitates per-config configuration and is intended for use with a
# add_custom_command() rule for generating an output file as generator
# expressions cannot be used with configure_file() at configuration time.
#
# Usage:
#
#   cmake [-D<var>[=<value>]...] -P pdmath_configure_file.cmake --
#                                   input output [args...]
#
# The input and output paths should be absolute paths as in script mode,
# CMAKE_CURRENT_SOURCE_DIR and CMAKE_CURRENT_BINARY_DIR are simply set to the
# current working directory. All arguments are passed to configure_file().
#
# IMPORTANT: This module assumes that -- has been passed to CMake and it will
# be used to determine where the arguments needed for configure_file() start.
#

##
# Parse CMAKE_ARGV${N} arguments pass them to configure_file().
#
# We use a function to scope variables instead of issuing module commands.
#
function(pdmath_configure_file)
    # collect arguments into list after --
    # note: eventually we hit arg_i where CMAKE_ARGV${arg_i} is not defined
    set(arg_i 0)
    while(CMAKE_ARGV${arg_i})
        # if -- we can start parsing arguments
        if(CMAKE_ARGV${arg_i} STREQUAL "--")
            set(start_parsing TRUE)
        # start collecting arguments when start_parsing is TRUE else skip
        elseif(start_parsing)
            list(APPEND conf_args "${CMAKE_ARGV${arg_i}}")
        endif()
        # advance to next argument
        math(EXPR arg_i "${arg_i} + 1")
    endwhile()
    # if start_parsing was never set, -- is missing, so error out
    if(NOT start_parsing)
        message(FATAL_ERROR "-- missing from list of arguments")
    endif()
    # no arguments specified
    if(NOT conf_args)
        message(FATAL_ERROR "no arguments provided after --")
    endif()
    message(STATUS "conf_args ${conf_args}")
    # run configure file
    configure_file(${conf_args})
endfunction()

# only run in script mode
if(CMAKE_SCRIPT_MODE_FILE)
    pdmath_configure_file()
endif()
