#pragma once

#if defined(ASSETS_DECLSPEC)
#  if defined(ASSETS_BUILD)
#    define ASSETS_API __declspec(dllexport)
#  else
#    define ASSETS_API __declspec(dllimport)
#  endif
#else
#  define ASSETS_API __attribute__((visibility("default")))
#endif
