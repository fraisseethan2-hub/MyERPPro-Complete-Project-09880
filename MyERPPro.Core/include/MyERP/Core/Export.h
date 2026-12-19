#pragma once
#ifdef MYERP_CORE_EXPORTS
  #define MYERP_CORE_API __declspec(dllexport)
#else
  #define MYERP_CORE_API __declspec(dllimport)
#endif
