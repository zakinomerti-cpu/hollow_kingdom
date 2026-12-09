#pragma once

#include <windows.h>

#include <cstddef>

typedef void PyObject;
typedef std::ptrdiff_t PySize;

typedef void(__cdecl* PyInitializeFn)();
typedef void(__cdecl* PyFinalizeFn)();
typedef const char*(__cdecl* PyGetVersionFn)();
typedef int(__cdecl* PyRunSimpleStringFlagsFn)(const char*, void*);
typedef PyObject*(__cdecl* PyRunStringFlagsFn)(const char*, int, PyObject*, PyObject*, void*);
typedef PyObject*(__cdecl* PyImportModuleFn)(const char*);
typedef PyObject*(__cdecl* PyModuleGetDictFn)(PyObject*);
typedef PyObject*(__cdecl* PyLongFromLongFn)(long);
typedef PyObject*(__cdecl* PyLongFromLongLongFn)(long long);
typedef PyObject*(__cdecl* PyLongFromUnsignedLongFn)(unsigned long);
typedef PyObject*(__cdecl* PyLongFromUnsignedLongLongFn)(unsigned long long);
typedef const char*(__cdecl* PyUnicodeAsUtf8Fn)(PyObject*);
typedef PyObject*(__cdecl* PyUnicodeFromWideCharFn)(const wchar_t*, PySize);
typedef PyObject*(__cdecl* PyUnicodeFromStringAndSizeFn)(const char*, PySize);
typedef double(__cdecl* PyFloatAsDoubleFn)(PyObject*);
typedef PyObject*(__cdecl* PyFloatFromDoubleFn)(double);
typedef PyObject*(__cdecl* PyListNewFn)(PySize);
typedef PySize(__cdecl* PyListSizeFn)(PyObject*);
typedef PyObject*(__cdecl* PyListGetItemFn)(PyObject*, PySize);
typedef int(__cdecl* PyListSetItemFn)(PyObject*, PySize, PyObject*);
typedef int(__cdecl* PyListAppendFn)(PyObject*, PyObject*);
typedef PyObject*(__cdecl* PyDictNewFn)();
typedef PyObject*(__cdecl* PyDictGetItemStringFn)(PyObject*, const char*);
typedef PySize(__cdecl* PyDictSizeFn)(PyObject*);
typedef PyObject*(__cdecl* PyDictGetItemFn)(PyObject*, PyObject*);
typedef int(__cdecl* PyDictSetItemFn)(PyObject*, PyObject*, PyObject*);
typedef int(__cdecl* PyDictSetItemStringFn)(PyObject*, const char*, PyObject*);
typedef PyObject*(__cdecl* PyTupleNewFn)(PySize);
typedef PySize(__cdecl* PyTupleSizeFn)(PyObject*);
typedef PyObject*(__cdecl* PyTupleGetItemFn)(PyObject*, PySize);
typedef int(__cdecl* PyTupleSetItemFn)(PyObject*, PySize, PyObject*);
typedef PyObject*(__cdecl* PyObjectCallObjectFn)(PyObject*, PyObject*);
typedef int(__cdecl* PyCallableCheckFn)(PyObject*);
typedef void(__cdecl* PyDecRefFn)(PyObject*);
typedef PyObject*(__cdecl* PySysGetObjectFn)(const char*);
typedef PyObject*(__cdecl* PyObjectGetAttrStringFn)(PyObject*, const char*);
typedef void(__cdecl* PyErrPrintFn)();
typedef PyObject*(__cdecl* PyErrOccurredFn)();

extern PyInitializeFn Py_Initialize;
extern PyFinalizeFn Py_Finalize;
extern PyGetVersionFn Py_GetVersion;
extern PyRunSimpleStringFlagsFn PyRun_SimpleStringFlags;
extern PyRunStringFlagsFn PyRun_StringFlags;
extern PyImportModuleFn PyImport_ImportModule;
extern PyModuleGetDictFn PyModule_GetDict;
extern PyLongFromLongFn PyLong_FromLong;
extern PyLongFromLongLongFn PyLong_FromLongLong;
extern PyLongFromUnsignedLongFn PyLong_FromUnsignedLong;
extern PyLongFromUnsignedLongLongFn PyLong_FromUnsignedLongLong;
extern PyUnicodeAsUtf8Fn PyUnicode_AsUTF8;
extern PyUnicodeFromWideCharFn PyUnicode_FromWideChar;
extern PyUnicodeFromStringAndSizeFn PyUnicode_FromStringAndSize;
extern PyFloatAsDoubleFn PyFloat_AsDouble;
extern PyFloatFromDoubleFn PyFloat_FromDouble;
extern PyListNewFn PyList_New;
extern PyListSizeFn PyList_Size;
extern PyListGetItemFn PyList_GetItem;
extern PyListSetItemFn PyList_SetItem;
extern PyListAppendFn PyList_Append;
extern PyDictNewFn PyDict_New;
extern PyDictGetItemStringFn PyDict_GetItemString;
extern PyDictSizeFn PyDict_Size;
extern PyDictGetItemFn PyDict_GetItem;
extern PyDictSetItemFn PyDict_SetItem;
extern PyDictSetItemStringFn PyDict_SetItemString;
extern PyTupleNewFn PyTuple_New;
extern PyTupleSizeFn PyTuple_Size;
extern PyTupleGetItemFn PyTuple_GetItem;
extern PyTupleSetItemFn PyTuple_SetItem;
extern PyObjectCallObjectFn PyObject_CallObject;
extern PyCallableCheckFn PyCallable_Check;
extern PyDecRefFn Py_DecRef;
extern PySysGetObjectFn PySys_GetObject;
extern PyObjectGetAttrStringFn PyObject_GetAttrString;
extern PyErrPrintFn PyErr_Print;
extern PyErrOccurredFn PyErr_Occurred;

class PyMachine {
public:
    PyMachine(const char* dllPath);
    ~PyMachine();

private:
    HMODULE library_ = nullptr;
};
