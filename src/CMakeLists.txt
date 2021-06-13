list(APPEND SOURCE_FILES
    main.cc
    tray.cc
    utils.cc
    notify.cc
    cputemp.cc
    max_percent.cc
    resource.rc
)

add_executable(${PROJECT_NAME} WIN32 ${SOURCE_FILES})

set_target_properties(${PROJECT_NAME} PROPERTIES
    CXX_STANDARD 20
)

target_link_libraries(${PROJECT_NAME}
    WinToast spdlog::spdlog
)

target_include_directories(${PROJECT_NAME} PUBLIC
    ../third_party/spdlog/include
    $<BUILD_INTERFACE:${CMAKE_CURRENT_LIST_DIR}>
)
