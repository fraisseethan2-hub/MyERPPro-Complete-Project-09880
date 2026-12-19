file(GLOB_RECURSE MOD_SOURCES CONFIGURE_DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/src/*.cpp")
file(GLOB_RECURSE MOD_HEADERS CONFIGURE_DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/include/*.h")

myerp_add_module(MyERPPro.Reporting MYERP_REPORTING
    SOURCES ${MOD_SOURCES}
    HEADERS ${MOD_HEADERS}
    DEPS MyERPPro.Core MyERPPro.Data MyERPPro.Sales MyERPPro.Inventory MyERPPro.Accounting MyERPPro.Business nlohmann_json::nlohmann_json
)
