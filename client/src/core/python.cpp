#include "Python.h"
#include <windows.h>
#include <stdexcept>
#include <iostream>

PyInitializeFn Py_Initialize = nullptr;
PyFinalizeFn Py_Finalize = nullptr;
PyGetVersionFn Py_GetVersion = nullptr;
PyRunSimpleStringFlagsFn PyRun_SimpleStringFlags = nullptr;
PyRunStringFlagsFn PyRun_StringFlags = nullptr;
PyImportModuleFn PyImport_ImportModule = nullptr;
PyModuleGetDictFn PyModule_GetDict = nullptr;
PyLongFromLongFn PyLong_FromLong = nullptr;
PyLongFromLongLongFn PyLong_FromLongLong = nullptr;
PyLongFromUnsignedLongFn PyLong_FromUnsignedLong = nullptr;
PyLongFromUnsignedLongLongFn PyLong_FromUnsignedLongLong = nullptr;
PyUnicodeAsUtf8Fn PyUnicode_AsUTF8 = nullptr;
PyUnicodeFromWideCharFn PyUnicode_FromWideChar = nullptr;
PyUnicodeFromStringAndSizeFn PyUnicode_FromStringAndSize = nullptr;
PyFloatAsDoubleFn PyFloat_AsDouble = nullptr;
PyFloatFromDoubleFn PyFloat_FromDouble = nullptr;
PyListNewFn PyList_New = nullptr;
PyListSizeFn PyList_Size = nullptr;
PyListGetItemFn PyList_GetItem = nullptr;
PyListSetItemFn PyList_SetItem = nullptr;
PyListAppendFn PyList_Append = nullptr;
PyDictNewFn PyDict_New = nullptr;
PyDictGetItemStringFn PyDict_GetItemString = nullptr;
PyDictSizeFn PyDict_Size = nullptr;
PyDictGetItemFn PyDict_GetItem = nullptr;
PyDictSetItemFn PyDict_SetItem = nullptr;
PyDictSetItemStringFn PyDict_SetItemString = nullptr;
PyTupleNewFn PyTuple_New = nullptr;
PyTupleSizeFn PyTuple_Size = nullptr;
PyTupleGetItemFn PyTuple_GetItem = nullptr;
PyTupleSetItemFn PyTuple_SetItem = nullptr;
PyObjectCallObjectFn PyObject_CallObject = nullptr;
PyCallableCheckFn PyCallable_Check = nullptr;
PyDecRefFn Py_DecRef = nullptr;
PySysGetObjectFn PySys_GetObject = nullptr;
PyObjectGetAttrStringFn PyObject_GetAttrString = nullptr;
PyErrPrintFn PyErr_Print = nullptr;
PyErrOccurredFn PyErr_Occurred = nullptr;

PyMachine::PyMachine(const char* dllPath) {
	library_ = LoadLibraryA(dllPath);
	if (library_ == nullptr) {
		std::cerr << "WinAPI Error: " << GetLastError() << std::endl;
		throw std::runtime_error("Could not load Python DLL");
	}

	Py_Initialize = (PyInitializeFn)GetProcAddress(library_, "Py_Initialize");
	Py_Finalize = (PyFinalizeFn)GetProcAddress(library_, "Py_Finalize");
	Py_GetVersion = (PyGetVersionFn)GetProcAddress(library_, "Py_GetVersion");
	PyRun_SimpleStringFlags = (PyRunSimpleStringFlagsFn)GetProcAddress(library_, "PyRun_SimpleStringFlags");
	PyRun_StringFlags = (PyRunStringFlagsFn)GetProcAddress(library_, "PyRun_StringFlags");
	PyImport_ImportModule = (PyImportModuleFn)GetProcAddress(library_, "PyImport_ImportModule");
	PyModule_GetDict = (PyModuleGetDictFn)GetProcAddress(library_, "PyModule_GetDict");
	PyLong_FromLong = (PyLongFromLongFn)GetProcAddress(library_, "PyLong_FromLong");
	PyLong_FromLongLong = (PyLongFromLongLongFn)GetProcAddress(library_, "PyLong_FromLongLong");
	PyLong_FromUnsignedLong = (PyLongFromUnsignedLongFn)GetProcAddress(library_, "PyLong_FromUnsignedLong");
	PyLong_FromUnsignedLongLong = (PyLongFromUnsignedLongLongFn)GetProcAddress(library_, "PyLong_FromUnsignedLongLong");
	PyUnicode_AsUTF8 = (PyUnicodeAsUtf8Fn)GetProcAddress(library_, "PyUnicode_AsUTF8");
	PyUnicode_FromWideChar = (PyUnicodeFromWideCharFn)GetProcAddress(library_, "PyUnicode_FromWideChar");
	PyUnicode_FromStringAndSize = (PyUnicodeFromStringAndSizeFn)GetProcAddress(library_, "PyUnicode_FromStringAndSize");
	PyFloat_AsDouble = (PyFloatAsDoubleFn)GetProcAddress(library_, "PyFloat_AsDouble");
	PyFloat_FromDouble = (PyFloatFromDoubleFn)GetProcAddress(library_, "PyFloat_FromDouble");
	PyList_New = (PyListNewFn)GetProcAddress(library_, "PyList_New");
	PyList_Size = (PyListSizeFn)GetProcAddress(library_, "PyList_Size");
	PyList_GetItem = (PyListGetItemFn)GetProcAddress(library_, "PyList_GetItem");
	PyList_SetItem = (PyListSetItemFn)GetProcAddress(library_, "PyList_SetItem");
	PyList_Append = (PyListAppendFn)GetProcAddress(library_, "PyList_Append");
	PyDict_New = (PyDictNewFn)GetProcAddress(library_, "PyDict_New");
	PyDict_GetItemString = (PyDictGetItemStringFn)GetProcAddress(library_, "PyDict_GetItemString");
	PyDict_Size = (PyDictSizeFn)GetProcAddress(library_, "PyDict_Size");
	PyDict_GetItem = (PyDictGetItemFn)GetProcAddress(library_, "PyDict_GetItem");
	PyDict_SetItem = (PyDictSetItemFn)GetProcAddress(library_, "PyDict_SetItem");
	PyDict_SetItemString = (PyDictSetItemStringFn)GetProcAddress(library_, "PyDict_SetItemString");
	PyTuple_New = (PyTupleNewFn)GetProcAddress(library_, "PyTuple_New");
	PyTuple_Size = (PyTupleSizeFn)GetProcAddress(library_, "PyTuple_Size");
	PyTuple_GetItem = (PyTupleGetItemFn)GetProcAddress(library_, "PyTuple_GetItem");
	PyTuple_SetItem = (PyTupleSetItemFn)GetProcAddress(library_, "PyTuple_SetItem");
	PyObject_CallObject = (PyObjectCallObjectFn)GetProcAddress(library_, "PyObject_CallObject");
	PyCallable_Check = (PyCallableCheckFn)GetProcAddress(library_, "PyCallable_Check");
	Py_DecRef = (PyDecRefFn)GetProcAddress(library_, "Py_DecRef");
	PySys_GetObject = (PySysGetObjectFn)GetProcAddress(library_, "PySys_GetObject");
	PyObject_GetAttrString = (PyObjectGetAttrStringFn)GetProcAddress(library_, "PyObject_GetAttrString");
	PyErr_Print = (PyErrPrintFn)GetProcAddress(library_, "PyErr_Print");
	PyErr_Occurred = (PyErrOccurredFn)GetProcAddress(library_, "PyErr_Occurred");

	Py_Initialize();
}

PyMachine::~PyMachine() {
	Py_Finalize();
	FreeLibrary((HMODULE)library_);
}
