// dllmain.cpp: определяет точку входа для приложения DLL.
#include "pch.h"
#include "Windows.h"
#include "Global.h"
#include "CalcServer.h"
#include "DateServer.h"
#include "ReverseServer.h"
#include "DefineTableService.h"

#define _CRT_SECURE_NO_WARNINGS

BEGIN_TABLESERVICE
ENTRYSERVICE("Calc", CalcServer),
ENTRYSERVICE("Date", DateServer),
ENTRYSERVICE("Reverse", ReverseServer)
END_TABLESERVICE;

extern "C" __declspec(dllexport) HANDLE SSS(char* id, LPVOID prm) {
	HANDLE rc = NULL;
	int  i = 0;
	while (i < SIZETS && strcmp(TABLESERVICE_ID(i), id) != 0)i++;
	if (i < SIZETS)
		rc = CreateThread(NULL, NULL, TABLESERVICE_FN(i), prm, NULL, NULL);
	return rc;
};

BOOL APIENTRY DllMain(HANDLE hinst, DWORD  rcall, LPVOID wres) {
	return TRUE;
}

