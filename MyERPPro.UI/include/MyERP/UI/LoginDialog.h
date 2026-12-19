#pragma once
#include "MyERP/UI/Export.h"
#include "MyERP/Data/Database.h"
#include "MyERP/Security/SecurityManager.h"
#include <windows.h>

namespace MyERP::UI {

class MYERP_UI_API LoginDialog {
public:
    static bool Show(HINSTANCE hInstance, Data::Database& db, Security::SecurityManager& security);
};

} // namespace MyERP::UI
