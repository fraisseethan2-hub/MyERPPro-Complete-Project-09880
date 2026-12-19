#pragma once
#ifdef MYERP_SECURITY_EXPORTS
  #define MYERP_SECURITY_API __declspec(dllexport)
#else
  #define MYERP_SECURITY_API __declspec(dllimport)
#endif
