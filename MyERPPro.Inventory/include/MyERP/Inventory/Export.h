#pragma once
#ifdef MYERP_INVENTORY_EXPORTS
  #define MYERP_INVENTORY_API __declspec(dllexport)
#else
  #define MYERP_INVENTORY_API __declspec(dllimport)
#endif
