#pragma once
#include <QtGlobal>

// Sous Windows, une DLL doit déclarer explicitement ce qu'elle exporte (classes Qt comprises).
#if defined(PROMEDIA_CORE_LIBRARY)
#  define PROMEDIA_EXPORT Q_DECL_EXPORT
#else
#  define PROMEDIA_EXPORT Q_DECL_IMPORT
#endif
