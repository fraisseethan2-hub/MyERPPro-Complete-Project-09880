#pragma once
#ifdef MYERP_DATA_EXPORTS
  #define MYERP_DATA_API __declspec(dllexport)
#else
  #define MYERP_DATA_API __declspec(dllimport)
#endif
