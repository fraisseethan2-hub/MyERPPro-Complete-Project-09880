#pragma once
#ifdef MYERP_BUSINESS_EXPORTS
  #define MYERP_BUSINESS_API __declspec(dllexport)
#else
  #define MYERP_BUSINESS_API __declspec(dllimport)
#endif
