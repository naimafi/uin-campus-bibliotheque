# Module bibliotheque : depend du socle, ne le modifie pas.
file(GLOB sources_bibliotheque CONFIGURE_DEPENDS src/*.cpp)

add_library(uincampus_bibliotheque ${sources_bibliotheque})
target_include_directories(uincampus_bibliotheque PUBLIC include)
target_link_libraries(uincampus_bibliotheque
    PUBLIC uincampus_core
    PRIVATE uincampus_options)

if(EXISTS ${CMAKE_CURRENT_SOURCE_DIR}/app/main.cpp)
    add_executable(uin-bibliotheque app/main.cpp)
    target_link_libraries(uin-bibliotheque
        PRIVATE uincampus_bibliotheque uincampus_options)
endif()

if(EXISTS ${CMAKE_CURRENT_SOURCE_DIR}/tests/verification.cpp)
    add_executable(verification-bibliotheque tests/verification.cpp)
    target_link_libraries(verification-bibliotheque
        PRIVATE uincampus_bibliotheque uincampus_options)
endif()
