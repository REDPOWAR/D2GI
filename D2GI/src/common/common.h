#pragma once

#define NOMINMAX
#include <windows.h>
#include <tchar.h>
#include <stdio.h>

#define T TEXT


#ifdef UNICODE
#define ASCII_STR TEXT("%S")
#else
#define ASCII_STR TEXT("%s")
#endif


#define RELEASE(x) {if((x) != NULL) {(x)->Release(); (x) = NULL;} }
#define DEL(x)     {if((x) != NULL) {delete (x); (x) = NULL;}}

