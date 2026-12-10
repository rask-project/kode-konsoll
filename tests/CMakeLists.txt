qt_add_executable(tst_shellstart tst_shellstart.cpp)
target_link_libraries(tst_shellstart PRIVATE konsoll_core Qt6::Test)
target_compile_options(tst_shellstart PRIVATE -fno-exceptions)
add_test(NAME tst_shellstart COMMAND tst_shellstart)
set_tests_properties(tst_shellstart PROPERTIES ENVIRONMENT "QT_QPA_PLATFORM=offscreen")

# The tabs over real Konsoll sessions (a shell here), without Kode.
qt_add_executable(tst_tabs tst_tabs.cpp ../src/TerminalTabs.h ../src/TerminalTabs.cpp ../src/Terminals.h ../src/Terminals.cpp)
target_link_libraries(tst_tabs PRIVATE konsoll_core Konsoll::Terminal Konsoll::TerminalPlugin KodeSdk::Sdk Qt6::Test)
target_compile_options(tst_tabs PRIVATE -fno-exceptions)
add_test(NAME tst_tabs COMMAND tst_tabs)
set_tests_properties(tst_tabs PROPERTIES ENVIRONMENT "QT_QPA_PLATFORM=offscreen")

# The Terminal page loaded as Kode loads it (the plugin's library from build/plugin), over a stand-in Host.
qt_add_executable(tst_page tst_page.cpp)
target_link_libraries(tst_page PRIVATE KodeSdk::Sdk Qt6::Quick Qt6::Test)
target_compile_definitions(tst_page PRIVATE
    PLUGIN_QML="${CMAKE_BINARY_DIR}/plugin/qml"
    SDK_QML="$<JOIN:${KodeSdk_QML_DIRS},:>"
)
target_compile_options(tst_page PRIVATE -fno-exceptions)
add_dependencies(tst_page kodeplugin_konsoll)
add_test(NAME tst_page COMMAND tst_page)
set_tests_properties(tst_page PROPERTIES ENVIRONMENT "QT_QPA_PLATFORM=offscreen")
