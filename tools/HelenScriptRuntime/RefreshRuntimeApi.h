#pragma once
/** @brief Explicit DLL import selection keeps refresh installation and activation in one module; ordinary static builds retain direct linkage. */
#if defined(HELEN_REFRESH_SHARED_IMPORT)
#define HELEN_REFRESH_API __declspec(dllimport)
#else
#define HELEN_REFRESH_API
#endif
