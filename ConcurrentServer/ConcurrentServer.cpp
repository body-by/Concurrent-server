#define _CRT_SECURE_NO_WARNINGS

#include "Global.h"
#include "AcceptServer.h"
#include "DispathServer.h"
#include "GarbageCleaner.h"
#include "ConsolePipe.h"
#include "ResponseServer.h"
#include "tchar.h"


int _tmain(int argc, _TCHAR* argv[]) {
	setlocale(LC_ALL, "Russian");

	try {

		if (argc > 1) {
			int tmp = atoi(argv[1]);
			if (tmp >= 0 && tmp <= 65535) {
				port = atoi(argv[1]);
				cout << "Задан TCP-порт: " << port << endl;
			}
			else {
				cout << "Задан неверный TCP-порт" << endl;
			}
		}
		else {
			cout << "Используется TCP порт по умолчанию: " << port << endl;
		}

		if (argc > 2) {
			int tmp = atoi(argv[2]);
			if (tmp >= 0 && tmp <= 65535) {
				uport = atoi(argv[2]);
				cout << "Задан UDP-порт: " << uport << endl;
			}
			else {
				cout << "Задан неверный UDP-порт" << endl;
			}
		}
		else {
			cout << "Используется UDP порт по умолчанию: " << uport << endl;
		}

		if (argc > 3) { //3 параметр - имя библиотеки
			dllname = argv[3];
		}

		if (argc > 4) {
			npname = argv[4];
			cout << "Задано имя именованного канала: " << npname << endl;
		}
		else cout << "Используется имя именованного канала по умолчанию: " << npname << endl;

		if (argc > 5) {
			ucall = argv[5];
			cout << "Задан позывной:   " << ucall << endl;
		}
			cout << "Используется позывной по умолчанию: " << ucall << endl;
		srand((unsigned)time(NULL));

		volatile TalkersCommand  cmd = START;

		InitializeCriticalSection(&scListContact);

		InitializeCriticalSection(&scServiceLibs);

		ServiceLibrary lib;
		lib.name = dllname;
		lib.hLib = LoadLibrary(dllname);

		if (lib.hLib != NULL) {
			lib.SSS = (HANDLE(*)(char*, LPVOID))GetProcAddress(lib.hLib, "SSS");
			if (lib.SSS != NULL) {
				EnterCriticalSection(&scServiceLibs);
				ServiceLibraries.push_back(lib);
				LeaveCriticalSection(&scServiceLibs);
				cout << "Загружена DLL по умолчанию: " << dllname << endl;
			}
		}
		else throw "Ошибка загрузки библиотеки!";


		const char* dllname2 = "Service_Library2";
		ServiceLibrary lib2;
		lib2.name = dllname2;                         
		lib2.hLib = LoadLibrary(dllname2);            
		if (lib2.hLib != NULL) {
			lib2.SSS = (HANDLE(*)(char*, LPVOID))GetProcAddress(lib2.hLib, "SSS"); 
			if (lib2.SSS != NULL) {
				EnterCriticalSection(&scServiceLibs);
				ServiceLibraries.push_back(lib2);
				LeaveCriticalSection(&scServiceLibs);
				cout << "Загружена DLL: " << dllname2 << endl;
			}
		}
		else throw "Ошибка загрузки библиотеки!";

		hAcceptServer = CreateThread(NULL, NULL, AcceptServer, (LPVOID)&cmd, NULL, NULL);            //main
		HANDLE hDispathServer = CreateThread(NULL, NULL, DispathServer, (LPVOID)&cmd, NULL, NULL);

		HANDLE hConsolePipe = CreateThread(NULL, NULL, ConsolePipe, (LPVOID)&cmd, NULL, NULL);       //main - Сервер именованного канала
		HANDLE hGarbageCleaner = CreateThread(NULL, NULL, GarbageCleaner, (LPVOID)&cmd, NULL, NULL); //main


		HANDLE hResponseServer = CreateThread(NULL, NULL, ResponseServer, (LPVOID)&cmd, NULL, NULL);
			
		SetThreadPriority(hAcceptServer, THREAD_PRIORITY_HIGHEST);			//более активным станет подключение клиентов
		SetThreadPriority(hGarbageCleaner, THREAD_PRIORITY_BELOW_NORMAL);	//пониженный (в фоновом режиме)
		SetThreadPriority(hConsolePipe, THREAD_PRIORITY_NORMAL);

		SetThreadPriority(hResponseServer, THREAD_PRIORITY_ABOVE_NORMAL);
		SetThreadPriority(hDispathServer, THREAD_PRIORITY_NORMAL);

		WaitForSingleObject(hAcceptServer, INFINITE);
		WaitForSingleObject(hDispathServer, INFINITE);
		WaitForSingleObject(hConsolePipe, INFINITE);
		WaitForSingleObject(hGarbageCleaner, INFINITE);
		WaitForSingleObject(hResponseServer, INFINITE);

		CloseHandle(hAcceptServer);
		CloseHandle(hDispathServer);
		CloseHandle(hGarbageCleaner);
		CloseHandle(hConsolePipe);
		CloseHandle(hResponseServer);

		DeleteCriticalSection(&scListContact);

		EnterCriticalSection(&scServiceLibs);
		for (auto& lib : ServiceLibraries) {
			FreeLibrary(lib.hLib);
		}
		ServiceLibraries.clear();
		LeaveCriticalSection(&scServiceLibs);

		DeleteCriticalSection(&scServiceLibs);

	}
	catch (...) {
		cout << "error" << endl;
	}

	system("pause");
	return 0;
}