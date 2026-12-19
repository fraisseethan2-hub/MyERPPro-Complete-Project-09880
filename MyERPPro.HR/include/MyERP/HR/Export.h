#pragma once
#ifdef MYERP_HR_EXPORTS
  #define MYERP_HR_API __declspec(dllexport)
#else
  #define MYERP_HR_API __declspec(dllimport)
#endif
