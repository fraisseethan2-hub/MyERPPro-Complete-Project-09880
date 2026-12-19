#pragma once
#ifdef MYERP_ACCOUNTING_EXPORTS
  #define MYERP_ACCOUNTING_API __declspec(dllexport)
#else
  #define MYERP_ACCOUNTING_API __declspec(dllimport)
#endif
