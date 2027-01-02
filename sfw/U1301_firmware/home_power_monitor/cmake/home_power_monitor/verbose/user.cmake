# Include paths:
#   <root>        project sources use root-relative includes (e.g.
#                 "core/pic32mzef_configuration.h")
#
# NOTE: this file must NOT list source files. The MPLAB VS Code extension
# regenerates cmake/home_power_monitor/verbose/.generated/file.cmake from
# .vscode/home_power_monitor.mplab.json; adding them here as well would
# compile translation units twice and fail the link with duplicate symbols.
set(HOME_POWER_MONITOR_INCLUDE_DIRS
    "${CMAKE_CURRENT_SOURCE_DIR}/../../.."
)

target_include_directories(home_power_monitor_verbose_verbose_XC32_compile PRIVATE ${HOME_POWER_MONITOR_INCLUDE_DIRS})
if (TARGET home_power_monitor_verbose_verbose_XC32_compile_cpp)
    target_include_directories(home_power_monitor_verbose_verbose_XC32_compile_cpp PRIVATE ${HOME_POWER_MONITOR_INCLUDE_DIRS})
endif()
