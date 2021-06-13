add_subdirectory(spdlog)

add_library(WinToast
WinToast/src/wintoastlib.cpp
)

target_include_directories(WinToast PUBLIC
    $<BUILD_INTERFACE:${CMAKE_CURRENT_LIST_DIR}/WinToast/src>
)

add_compile_definitions("NDEBUG") # Don't print WinToast debug messages.
