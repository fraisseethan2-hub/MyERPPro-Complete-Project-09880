file(GLOB_RECURSE MOD_SOURCES CONFIGURE_DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/src/*.cpp")
file(GLOB_RECURSE MOD_HEADERS CONFIGURE_DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/include/*.h")

myerp_add_module(MyERPPro.UI MYERP_UI
    SOURCES ${MOD_SOURCES}
    HEADERS ${MOD_HEADERS}
    DEPS MyERPPro.Core MyERPPro.Security MyERPPro.Data MyERPPro.Inventory MyERPPro.Sales MyERPPro.Accounting MyERPPro.HR MyERPPro.Business MyERPPro.Reporting
    SYSLIBS d2d1 dwrite windowscodecs comctl32 comdlg32 shell32 shlwapi ole32 uuid gdi32 user32 dwmapi uxtheme
)
