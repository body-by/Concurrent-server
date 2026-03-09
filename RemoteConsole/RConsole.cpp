#pragma comment(lib, "Ws2_32.lib")

#include <stdio.h>
#include <tchar.h>
#include "iostream"
#include "Windows.h"
#include "ctime"
#include <string>
using std::string;
using namespace std;

string GetErrorMsgText(int code) // cформировать текст ошибки
{
	char buff[50];
	DWORD bufflen = sizeof(buff);
	DWORD errorMessageID = ::GetLastError();
	if (errorMessageID == 0) {
		return std::string(); //No error message has been recorded
	}
	else {
		return std::system_category().message(errorMessageID);
	}
};
string SetPipeError(string msgText, int code)
{
	return msgText + to_string(code) + ". " + GetErrorMsgText(code) + '\n';
};


int _tmain(int argc, _TCHAR* argv[]) {
	setlocale(LC_ALL, "Russian");

	char ReadBuf[256] = "";
	char WriteBuf[256] = "";
	DWORD nBytesRead;
	DWORD nBytesWrite;

	#pragma region SecurityAttributes
		SECURITY_DESCRIPTOR* m_pSecDesc = (SECURITY_DESCRIPTOR*)LocalAlloc(LPTR, SECURITY_DESCRIPTOR_MIN_LENGTH);
		SECURITY_ATTRIBUTES m_pSecAttrib = { sizeof(SECURITY_ATTRIBUTES), m_pSecDesc, TRUE };
		InitializeSecurityDescriptor(m_pSecDesc, SECURITY_DESCRIPTOR_REVISION);
		SetSecurityDescriptorDacl(m_pSecDesc, TRUE, (PACL)NULL, FALSE);
	#pragma endregion


	int Code = 0;

	char serverName[256];
	char PipeName[512];
	bool result;

	try 
	{
		printf_s("\n ---------- Доступные команды ---------- \n");
		printf_s("1 - start       (разрешить подключение клиентов)\n");
		printf_s("2 - stop        (запретить подключение клиентов)\n");
		printf_s("3 - exit        (завершить работу сервера)\n");
		printf_s("4 - statistics  (вывод статистики)\n");
		printf_s("5 - wait        (приостановить подключение клиентов)\n");
		printf_s("6 - shutdown    (wait + exit)\n");
		printf_s("7 - load        LOAD_LIB <dll_name>\n");
		printf_s("8 - unload      UNLOAD_LIB <dll_name | ALL>\n");
		//printf_s("9 - list        список загруженных библиотек\n");
		printf_s("0 - закрыть консоль\n");
		printf_s("\n ---------- ---------- ---------- ---------- \n");

		cout << "Введите имя севера: ";
		cin >> serverName;
		result = sprintf_s(PipeName, "\\\\%s\\pipe\\cpipe", serverName);


		HANDLE hNamedPipe;
		if ((hNamedPipe = CreateFile(PipeName, GENERIC_READ | GENERIC_WRITE, 0, NULL, OPEN_EXISTING, 0, &m_pSecAttrib)) == INVALID_HANDLE_VALUE)
			throw SetPipeError("Ошибка при создании именнованного канала: ", WSAGetLastError());

		do {
			printf_s("Команда: ");
			cin >> Code;

			ZeroMemory(WriteBuf, sizeof(WriteBuf));
			ZeroMemory(ReadBuf, sizeof(ReadBuf));

			// ===== стандартные команды =====
			if (Code >= 1 && Code <= 6) {
				sprintf_s(WriteBuf, "%d", Code - 1);
			}
			// ===== LOAD =====
			else if (Code == 7) {
				char libname[128];
				cout << "Введите имя DLL (без .dll): ";
				cin >> libname;

				if (strlen(libname) == 0) {
					cout << "Использование: LOAD_LIB <dll_name>\n";
					continue;
				}

				sprintf_s(WriteBuf, "LOAD_LIB %s", libname);
			}
			// ===== UNLOAD =====
			else if (Code == 8) {
				char libname[128];
				cout << "Введите имя DLL или ALL: ";
				cin >> libname;

				if (strlen(libname) == 0) {
					cout << "Использование: UNLOAD_LIB <dll_name | ALL>\n";
					continue;
				}

				sprintf_s(WriteBuf, "UNLOAD_LIB %s", libname);
			}
			// ===== LIST =====
			else if (Code == 9) {
				sprintf_s(WriteBuf, "LIST_LIB");
			}
			// ===== EXIT CONSOLE =====
			else if (Code == 0) {
				break;
			}
			else {
				cout << "Неизвестная команда\n";
				continue;
			}

			if (!WriteFile(hNamedPipe, WriteBuf, strlen(WriteBuf) + 1, &nBytesWrite, NULL))
				throw "WriteFile error";

			if (!ReadFile(hNamedPipe, ReadBuf, sizeof(ReadBuf), &nBytesRead, NULL))
				throw "ReadFile error";

			cout << ReadBuf << endl;

		} while (true);


		if (!CloseHandle(hNamedPipe)) throw SetPipeError("CloseHandle: ", GetLastError());
	}
	catch (string ErrorPipeText)
	{
		cout << endl << ErrorPipeText;
	}
	cout << "RConsole остановлена\n\n";
	return 0;
}
