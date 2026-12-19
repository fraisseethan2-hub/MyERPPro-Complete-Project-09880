#pragma once
#ifdef MYERP_SALES_EXPORTS
  #define MYERP_SALES_API __declspec(dllexport)
#else
  #define MYERP_SALES_API __declspec(dllimport)
#endif
