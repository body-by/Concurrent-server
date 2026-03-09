#pragma once
#include "Global.h"

DWORD WINAPI ConsolePipe(LPVOID pPrm) {
	cout << "ConsolePipe работает\n";
	DWORD rc = 0;
	HANDLE hPipe;
	try 
	{
		char rnpname[50];
		strcpy_s(rnpname, "\\\\.\\pipe\\");
		strcat_s(rnpname, npname);
		if ((hPipe = CreateNamedPipe(rnpname, PIPE_ACCESS_DUPLEX, PIPE_TYPE_MESSAGE | PIPE_WAIT, 1, NULL, NULL, INFINITE, NULL)) == INVALID_HANDLE_VALUE) throw SetErrorMsgText("Create:", GetLastError());

		while (*((TalkersCommand*)pPrm) != EXIT) {
			if (!ConnectNamedPipe(hPipe, NULL)) throw SetErrorMsgText("Connect:", GetLastError());
			char ReadBuf[50], WriteBuf[50];
			DWORD nBytesRead = 0, nBytesWrite = 0;
			TalkersCommand SetCommand;
			bool serverCommand;

			//циклически  проверяет общую область памяти потоков
			while (*((TalkersCommand*)pPrm) != EXIT) {
				//после получения команды  getcommand запрашивает следующую команду управления сервером
				if (*((TalkersCommand*)pPrm) == GETCOMMAND) {

					if (!ReadFile(hPipe, ReadBuf, sizeof(ReadBuf), &nBytesRead, NULL)) break;
					if (nBytesRead > 0) {
						serverCommand = true;

						if (strncmp(ReadBuf, "LOAD_LIB", 8) == 0) {
							char libname[50];
							sscanf_s(ReadBuf, "LOAD_LIB %s", libname, 50);

							ServiceLibrary lib;
							lib.name = libname;
							lib.hLib = LoadLibrary(libname);

							if (lib.hLib != NULL) {
								lib.SSS = (HANDLE(*)(char*, LPVOID))GetProcAddress(lib.hLib, "SSS");
								if (lib.SSS != NULL) {
									EnterCriticalSection(&scServiceLibs);
									ServiceLibraries.push_back(lib);
									LeaveCriticalSection(&scServiceLibs);
									sprintf_s(WriteBuf, "Library %s loaded", libname);
									printf_s("Library %s loaded\n", libname);
								}
							}
							WriteFile(hPipe, WriteBuf, sizeof(WriteBuf), &nBytesWrite, NULL);
							continue;
						}

						if (strncmp(ReadBuf, "UNLOAD_LIB", 10) == 0) {
							char libname[50];
							sscanf_s(ReadBuf, "UNLOAD_LIB %s", libname, 50);

							EnterCriticalSection(&scServiceLibs);
							for (auto it = ServiceLibraries.begin(); it != ServiceLibraries.end();) {
								if (it->name == libname || strcmp(libname, "ALL") == 0) {
									printf_s("Library %s unloaded\n", it->name.c_str());
									FreeLibrary(it->hLib);
									it = ServiceLibraries.erase(it);
								}
								else ++it;
							}
							LeaveCriticalSection(&scServiceLibs);

							sprintf_s(WriteBuf, "Library unloaded");
							WriteFile(hPipe, WriteBuf, sizeof(WriteBuf), &nBytesWrite, NULL);
							continue;
						}

						if (strcmp(ReadBuf, "LIST_LIB") == 0) {
							EnterCriticalSection(&scServiceLibs);

							sprintf_s(WriteBuf, "Loaded libraries:\n");
							WriteFile(hPipe, WriteBuf, (DWORD)strlen(WriteBuf) + 1, &nBytesWrite, NULL);

							for (auto it = ServiceLibraries.begin(); it != ServiceLibraries.end(); ++it) {
								sprintf_s(WriteBuf, "%s\n", it->name.c_str());
								WriteFile(hPipe, WriteBuf, (DWORD)strlen(WriteBuf) + 1, &nBytesWrite, NULL);
							}

							LeaveCriticalSection(&scServiceLibs);
							continue;
						}



						int n = atoi(ReadBuf);
						
						switch (n) {
							case 0:
								sprintf_s(WriteBuf, "%s", "START");
								SetCommand = TalkersCommand::START;
								break;
							case 1:
								sprintf_s(WriteBuf, "%s", "STOP");
								SetCommand = TalkersCommand::STOP;
								break;
							case 2:
								sprintf_s(WriteBuf, "%s", "EXIT");
								SetCommand = TalkersCommand::EXIT;
								break;
							case 3:
								sprintf_s(WriteBuf, "\nАктивных: \t%i\nОтказов: \t%i\nЗакрытых: \t%i\n", Accept, Fail, Finished);
								serverCommand = false;
								break;
							case 4:
								sprintf_s(WriteBuf, "%s", "WAIT");
								SetCommand = TalkersCommand::WAIT;
								break;
							case 5:
								sprintf_s(WriteBuf, "%s", "SHUTDOWN");
								SetCommand = TalkersCommand::SHUTDOWN;
								break;
							default:
								sprintf_s(WriteBuf, "%s", "nocmd");
								serverCommand = false;
								break;
						}
						if (serverCommand == true) {
							*((TalkersCommand*)pPrm) = SetCommand;
							printf_s("ConsolePipe: команда %s\n", WriteBuf);
						}
						if (!WriteFile(hPipe, WriteBuf, sizeof(WriteBuf), &nBytesRead, NULL)) throw new string("CP WRITE ERROR");
					}
				}
				else Sleep(1000);
			}
			if (!DisconnectNamedPipe(hPipe)) throw SetErrorMsgText("disconnect:", GetLastError());
		}
		DisconnectNamedPipe(hPipe);
		CloseHandle(hPipe);
		cout << "ConsolePipe остановлен" << endl;
	}
	catch (string ErrorPipeText) {
		cout << ErrorPipeText << endl;
	}
	catch (...) {
		cout << "Error ConsolePipe" << endl;
	}
	ExitThread(rc);
}