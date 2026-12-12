//=========================================
/// \file    Assets_def.h
/// \brief   Defines symbol visibility for the Assets shared library.
//=========================================

#ifndef ASSETS_DEF_H
#define ASSETS_DEF_H

#if defined(_WIN32) || defined(__CYGWIN__)
#ifdef ASSETS_BUILD
#define ASSETS_API __declspec(dllexport)
#else
#define ASSETS_API __declspec(dllimport)
#endif

#elif __GNUC__ >= 4
#define ASSETS_API __attribute__((visibility("default")))
#else
#define ASSETS_API
#endif

#endif // ASSETS_DEF_H
