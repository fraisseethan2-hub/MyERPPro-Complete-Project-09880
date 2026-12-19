add_executable(MyERPPro.Tests
    src/test_main.cpp
)
set_target_properties(MyERPPro.Tests PROPERTIES
    OUTPUT_NAME "MyERPPro_Tests"
    CXX_STANDARD 20
    CXX_STANDARD_REQUIRED ON
)
target_link_libraries(MyERPPro.Tests PRIVATE
    MyERPPro.Core
    MyERPPro.Security
    MyERPPro.Data
    MyERPPro.Inventory
    MyERPPro.Sales
    MyERPPro.Accounting
    MyERPPro.HR
    MyERPPro.Business
    MyERPPro.Reporting
)
add_test(NAME MyERPPro_CoreAndBusiness_Tests COMMAND MyERPPro.Tests)
