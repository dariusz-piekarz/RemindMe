cmake_minimum_required(VERSION 3.20)

project(RemindMe LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_AUTOMOC ON)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)
set(CMAKE_AUTORCC ON)

find_package(Qt6 REQUIRED COMPONENTS Widgets LinguistTools SvgWidgets Network)

add_executable(RemindMe WIN32
    include/ui/MainWindow.hpp
    include/ui/DashboardView.hpp

    include/models/Exercise.hpp
    include/models/ScheduleEntry.hpp
    include/models/PortalSource.hpp
    include/models/TravelTrip.hpp

    include/core/ReminderScheduler.hpp
    include/core/ScheduleScheduler.hpp
    include/core/ScheduleManager.hpp
    include/core/PortalManager.hpp
    include/core/PortalScheduler.hpp
    include/core/TravelManager.hpp
    include/core/AutostartManager.hpp
    include/core/ExerciseManager.hpp
    include/core/ExerciseSelector.hpp
    include/ui/ExerciseTableModel.hpp
    include/ui/ExercisesView.hpp
    include/ui/ExerciseDialog.hpp
    include/ui/ScheduleDialog.hpp
    include/ui/ScheduleView.hpp
    include/ui/SettingsView.hpp
    include/ui/PortalDialog.hpp
    include/ui/PortalsView.hpp
    include/ui/TravelTripDialog.hpp
    include/ui/TravelExpenseDialog.hpp
    include/ui/PhotoPopup.hpp
    include/ui/TravelView.hpp
    include/services/ExerciseRepository.hpp
    include/services/ScheduleRepository.hpp
    include/services/PortalRepository.hpp
    include/services/PortalChecker.hpp
    include/services/TravelRepository.hpp
    include/services/ExifGpsReader.hpp

    src/ui/ExerciseTableModel.cpp
    src/ui/ExercisesView.cpp
    src/ui/ExerciseDialog.cpp
    src/ui/ScheduleDialog.cpp
    src/ui/ScheduleView.cpp
    src/ui/SettingsView.cpp
    src/ui/PortalDialog.cpp
    src/ui/PortalsView.cpp
    src/ui/TravelTripDialog.cpp
    src/ui/TravelExpenseDialog.cpp
    src/ui/PhotoPopup.cpp
    src/ui/TravelView.cpp
    src/ui/TravelViewMethods.cpp
    src/core/ReminderScheduler.cpp
    src/core/ScheduleScheduler.cpp
    src/core/ScheduleManager.cpp
    src/core/PortalManager.cpp
    src/core/PortalScheduler.cpp
    src/core/TravelManager.cpp
    src/core/AutostartManager.cpp
    src/main.cpp

    src/ui/MainWindow.cpp
    src/ui/DashboardView.cpp

    src/core/ExerciseManager.cpp
    src/core/ExerciseSelector.cpp
    src/services/ExerciseRepository.cpp
    src/services/ScheduleRepository.cpp
    src/services/PortalRepository.cpp
    src/services/PortalChecker.cpp
    src/services/TravelRepository.cpp
    src/services/ExifGpsReader.cpp

    resources/resources.qrc
)


target_include_directories(RemindMe PRIVATE include)
target_link_libraries(
    RemindMe
    PRIVATE Qt6::Widgets Qt6::SvgWidgets Qt6::Network
)

qt_add_translations(
    RemindMe
    TS_FILES resources/translations/remindme_en.ts
    RESOURCE_PREFIX "/i18n"
    LUPDATE_TARGET update_translations
    LRELEASE_TARGET release_translations
)

install(
    TARGETS RemindMe
    RUNTIME DESTINATION bin
)

qt_generate_deploy_app_script(
    TARGET RemindMe
    OUTPUT_SCRIPT deploy_script
    NO_UNSUPPORTED_PLATFORM_ERROR
)

install(SCRIPT "${deploy_script}")

set(CPACK_PACKAGE_NAME "RemindMe")
set(CPACK_PACKAGE_VENDOR "RemindMe")
set(CPACK_PACKAGE_DESCRIPTION_SUMMARY
    "RemindMe - przypomnienia o ćwiczeniach i zadaniach")
set(CPACK_PACKAGE_VERSION_MAJOR "1")
set(CPACK_PACKAGE_VERSION_MINOR "0")
set(CPACK_PACKAGE_VERSION_PATCH "0")
set(CPACK_PACKAGE_VERSION
    "${CPACK_PACKAGE_VERSION_MAJOR}.${CPACK_PACKAGE_VERSION_MINOR}.${CPACK_PACKAGE_VERSION_PATCH}")
set(CPACK_PACKAGE_INSTALL_DIRECTORY "RemindMe")
set(CPACK_PACKAGE_EXECUTABLES "RemindMe;RemindMe")
set(CPACK_CREATE_DESKTOP_LINKS "RemindMe")
set(CPACK_NSIS_PACKAGE_NAME "RemindMe")
set(CPACK_NSIS_DISPLAY_NAME "RemindMe")
set(CPACK_NSIS_ENABLE_UNINSTALL_BEFORE_INSTALL ON)
set(CPACK_NSIS_MODIFY_PATH OFF)
set(CPACK_NSIS_EXECUTABLES_DIRECTORY "bin")
set(CPACK_NSIS_INSTALLED_ICON_NAME "bin\\\\RemindMe.exe")
set(CPACK_GENERATOR "NSIS")

include(CPack)
