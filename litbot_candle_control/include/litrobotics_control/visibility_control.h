#ifndef LITROBOTICS_CONTROL__VISIBILITY_CONTROL_H_
#define LITROBOTICS_CONTROL__VISIBILITY_CONTROL_H_

// This logic was borrowed (then namespaced) from the examples on the gcc wiki:
//     https://gcc.gnu.org/wiki/Visibility

#if defined _WIN32 || defined __CYGWIN__
#ifdef __GNUC__
#define LITROBOTICS_CONTROL_EXPORT __attribute__((dllexport))
#define LITROBOTICS_CONTROL_IMPORT __attribute__((dllimport))
#else
#define LITROBOTICS_CONTROL_EXPORT __declspec(dllexport)
#define LITROBOTICS_CONTROL_IMPORT __declspec(dllimport)
#endif
#ifdef LITROBOTICS_CONTROL_BUILDING_DLL
#define LITROBOTICS_CONTROL_PUBLIC LITROBOTICS_CONTROL_EXPORT
#else
#define LITROBOTICS_CONTROL_PUBLIC LITROBOTICS_CONTROL_IMPORT
#endif
#define LITROBOTICS_CONTROL_PUBLIC_TYPE LITROBOTICS_CONTROL_PUBLIC
#define LITROBOTICS_CONTROL_LOCAL
#else
#define LITROBOTICS_CONTROL_EXPORT __attribute__((visibility("default")))
#define LITROBOTICS_CONTROL_IMPORT
#if __GNUC__ >= 4
#define LITROBOTICS_CONTROL_PUBLIC __attribute__((visibility("default")))
#define LITROBOTICS_CONTROL_LOCAL __attribute__((visibility("hidden")))
#else
#define LITROBOTICS_CONTROL_PUBLIC
#define LITROBOTICS_CONTROL_LOCAL
#endif
#define LITROBOTICS_CONTROL_PUBLIC_TYPE
#endif

#endif  // LITROBOTICS_CONTROL__VISIBILITY_CONTROL_H_