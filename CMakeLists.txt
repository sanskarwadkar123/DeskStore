
cmake_minimum_required(VERSION 3.21)

project(DeskStore
    VERSION 1.0
    LANGUAGES CXX
)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)

# Qt generates a DeskStore/ directory for the QML module in the build tree.
# Linux executables have no .exe suffix, so linking to build/DeskStore
# collides with that directory. Keep all executables together (including the
# test worker, which OperationExecutor discovers beside the running binary).
if(CMAKE_SYSTEM_NAME STREQUAL "Linux")
    set(CMAKE_RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/bin")
endif()

find_package(Qt6 REQUIRED COMPONENTS
    Core
    Gui
    Qml
    Quick
    QuickControls2
)

qt_standard_project_setup(REQUIRES 6.5)

if(QT_KNOWN_POLICY_QTP0004)
    qt_policy(SET QTP0004 NEW)
endif()

qt_add_executable(DeskStore
    src/main.cpp

    # Core backend
    src/core/SystemDetector.h
    src/core/SystemDetector.cpp
    src/core/DistributionProfile.h
    src/core/DistributionProfile.cpp
    src/core/PackageManager.h
    src/core/PackageManager.cpp

    # Session manager
    src/core/SessionManager.h
    src/core/SessionManager.cpp

    # Environment manager
    src/core/EnvironmentManager.h
    src/core/EnvironmentManager.cpp

    # Package manager factory
    src/core/PackageManagerFactory.h
    src/core/PackageManagerFactory.cpp

    # Data models
    src/models/DesktopEnvironment.h
    src/models/DesktopEnvironment.cpp
    src/models/EnvironmentCatalog.h
    src/models/EnvironmentCatalog.cpp

    # APT package manager
    src/package_managers/AptManager.h
    src/package_managers/AptManager.cpp

    # Pacman package manager
    src/package_managers/PacmanManager.h
    src/package_managers/PacmanManager.cpp

    # DNF package manager
    src/package_managers/DnfManager.h
    src/package_managers/DnfManager.cpp

    # Zypper package manager
    src/package_managers/ZypperManager.h
    src/package_managers/ZypperManager.cpp

    # Privilege service
    src/services/PrivilegeService.h
    src/services/PrivilegeService.cpp

    # Installer service
    src/services/InstallerService.h
    src/services/InstallerService.cpp

    # Operation executor
    src/services/OperationExecutor.h
    src/services/OperationExecutor.cpp
    src/services/PackageOperationPolicy.h
    src/services/PackageOperationPolicy.cpp
)

# Desktop environment catalog
qt_add_resources(DeskStore "catalog_resources"
    PREFIX "/"
    FILES
        data/environments.json
)

# QML frontend
qt_add_qml_module(DeskStore
    URI DeskStore
    VERSION 1.0

    QML_FILES
        qml/Main.qml
        qml/pages/Explore.qml
        qml/pages/EnvironmentDetails.qml
        qml/pages/Installed.qml
        qml/pages/Sessions.qml
        qml/pages/Settings.qml
        qml/components/OperationDialog.qml
        qml/components/TerminalOutput.qml
        qml/components/TerminalTestDialog.qml
        qml/components/OperationProgress.qml
        qml/components/SessionApplyDialog.qml
)

target_link_libraries(DeskStore PRIVATE
    Qt6::Core
    Qt6::Gui
    Qt6::Qml
    Qt6::Quick
    Qt6::QuickControls2
)
if(CMAKE_SYSTEM_NAME STREQUAL "Linux")
    find_package(Qt6 REQUIRED COMPONENTS DBus)
    target_link_libraries(DeskStore PRIVATE Qt6::DBus)
endif()
target_include_directories(DeskStore PRIVATE src/services)
# DeskStore asynchronous process test worker
find_package(Threads REQUIRED)

add_executable(DeskStoreTestWorker
    tests/TestWorker.cpp
)

target_link_libraries(DeskStoreTestWorker
    PRIVATE Threads::Threads
)

add_dependencies(DeskStore DeskStoreTestWorker)

add_executable(DeskStoreHelper
    src/helper/main.cpp
    src/helper/TrustedStateDirectory.cpp
    src/services/PackageOperationPolicy.cpp
    src/core/DistributionProfile.cpp
)
set_target_properties(DeskStoreHelper PROPERTIES OUTPUT_NAME deskstore-helper)
target_link_libraries(DeskStoreHelper PRIVATE Qt6::Core)

if(CMAKE_SYSTEM_NAME STREQUAL "Linux")
    install(TARGETS DeskStore DeskStoreTestWorker RUNTIME DESTINATION bin)
    install(TARGETS DeskStoreHelper RUNTIME DESTINATION libexec)
    install(FILES packaging/linux/deskstore.desktop
        DESTINATION share/applications)

    # Native Debian package: build on the target Linux distribution, not Windows.
    set(CPACK_GENERATOR "DEB")
    set(CPACK_PACKAGE_NAME "deskstore")
    set(CPACK_PACKAGE_VERSION "${PROJECT_VERSION}")
    set(CPACK_PACKAGE_DESCRIPTION_SUMMARY "Linux desktop environment manager")
    set(CPACK_PACKAGE_CONTACT "DeskStore maintainers")
    set(CPACK_PACKAGING_INSTALL_PREFIX "/usr")
    set(CPACK_DEBIAN_FILE_NAME DEB-DEFAULT)
    set(CPACK_DEBIAN_PACKAGE_SECTION "utils")
    set(CPACK_DEBIAN_PACKAGE_SHLIBDEPS ON)
    set(CPACK_DEBIAN_PACKAGE_DEPENDS "pkexec, qml6-module-qtquick, qml6-module-qtquick-controls, qml6-module-qtquick-layouts, qml6-module-qtquick-templates, qml6-module-qtquick-window, qml6-module-qtqml-workerscript, qml6-module-qtqml-models")
    include(CPack)
endif()

include(CTest)
if(BUILD_TESTING)
    find_package(Qt6 REQUIRED COMPONENTS Test)

    add_executable(DeskStoreCancellationTests
        tests/OperationCancellationTests.cpp
        src/services/OperationExecutor.h
        src/services/OperationExecutor.cpp
        src/services/PackageOperationPolicy.cpp
        src/services/PrivilegeService.h
        src/services/PrivilegeService.cpp
        src/core/DistributionProfile.cpp
    )
    target_link_libraries(DeskStoreCancellationTests PRIVATE Qt6::Core Qt6::Qml Qt6::Test)
    add_dependencies(DeskStoreCancellationTests DeskStoreTestWorker)

    if(WIN32)
        add_test(NAME DeskStoreBackendTests COMMAND DeskStore --backend-tests-only)
        set_tests_properties(DeskStoreBackendTests PROPERTIES
            ENVIRONMENT "QT_QPA_PLATFORM=offscreen"
            FAIL_REGULAR_EXPRESSION "\\[FAIL\\];Failed: [1-9]"
            TIMEOUT 90
        )
    endif()
    add_test(NAME DeskStoreCancellationTests COMMAND DeskStoreCancellationTests)
    set_tests_properties(DeskStoreCancellationTests PROPERTIES TIMEOUT 90)

    add_executable(DeskStorePolicyTests tests/PackageOperationPolicyTests.cpp
        src/services/PackageOperationPolicy.cpp src/core/DistributionProfile.cpp
        src/helper/TrustedStateDirectory.cpp)
    target_link_libraries(DeskStorePolicyTests PRIVATE Qt6::Core Qt6::Test)
    qt_add_resources(DeskStorePolicyTests "policy_test_catalog" PREFIX "/"
        FILES data/environments.json)
    add_test(NAME DeskStorePolicyTests COMMAND DeskStorePolicyTests)
    add_executable(DeskStoreSessionApplyTests tests/SessionApplyTests.cpp
        src/core/SessionManager.cpp src/core/SessionManager.h)
    target_link_libraries(DeskStoreSessionApplyTests PRIVATE Qt6::Core Qt6::Test)
    if(CMAKE_SYSTEM_NAME STREQUAL "Linux")
        target_link_libraries(DeskStoreSessionApplyTests PRIVATE Qt6::DBus)
    endif()
    add_test(NAME DeskStoreSessionApplyTests COMMAND DeskStoreSessionApplyTests)
    add_test(NAME DeskStoreHelperRejectsInvalidRequest COMMAND DeskStoreHelper invalid kde-plasma)
    set_tests_properties(DeskStoreHelperRejectsInvalidRequest PROPERTIES WILL_FAIL TRUE)
endif()
