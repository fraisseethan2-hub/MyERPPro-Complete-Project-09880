#pragma once
#ifdef MYERP_REPORTING_EXPORTS
  #define MYERP_REPORTING_API __declspec(dllexport)
#else
  #define MYERP_REPORTING_API __declspec(dllimport)
#endif
