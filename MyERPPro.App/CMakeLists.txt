add_executable(MyERPPro.App WIN32
    src/main.cpp
    ${CMAKE_SOURCE_DIR}/Resources/MyERPPro.rc
)
set_target_properties(MyERPPro.App PROPERTIES
    OUTPUT_NAME "MyERPPro"
    CXX_STANDARD 20
    CXX_STANDARD_REQUIRED ON
)
target_include_directories(MyERPPro.App PRIVATE
    ${CMAKE_SOURCE_DIR}/Resources
)
if(MSVC)
    target_link_options(MyERPPro.App PRIVATE
        "/MANIFESTINPUT:${CMAKE_SOURCE_DIR}/Resources/MyERPPro.manifest"
    )
endif()
target_link_libraries(MyERPPro.App PRIVATE
    MyERPPro.Core
    MyERPPro.Security
    MyERPPro.Data
    MyERPPro.Inventory
    MyERPPro.Sales
    MyERPPro.Accounting
    MyERPPro.HR
    MyERPPro.Business
    MyERPPro.Reporting
    MyERPPro.UI
    shell32
    ole32
    comctl32
    user32
    gdi32
)
