#pragma once
#ifdef MYERP_UI_EXPORTS
  #define MYERP_UI_API __declspec(dllexport)
#else
  #define MYERP_UI_API __declspec(dllimport)
#endif
