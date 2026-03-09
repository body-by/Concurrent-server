//Global DLL
#pragma once
#include "locale.h"
#include <iostream>
#include "Winsock2.h"              
#pragma comment(lib,"WS2_32.lib")
#include "Windows.h"
#include <string>
#include <list>
#include <time.h>

#define _CRT_SECURE_NO_WARNINGS

using std::string;
using std::list;

// Команды получаемые от RConsole
enum TalkersCommand { START, STOP, EXIT, STATISTICS, WAIT, SHUTDOWN, GETCOMMAND };

// Статистика подключений
volatile LONG Accept = 0;  // Количество подключений
volatile LONG Fail = 0;    // Неудачные подключения
volatile LONG Finished = 0;// Завершенные удачно
volatile LONG ClientServiceNumber = 0;    // Подключения в текущий момент

#pragma region ListContact
CRITICAL_SECTION scListContact;// Критическая секция

struct Param {
	TalkersCommand cmd;
	int port;
};

struct Contact         // элемент списка подключений       
{
	enum TE {               // состояние  сервера подключения  
		EMPTY,              // пустой элемент списка подключений 
		ACCEPT,             // подключен (accept), но не обслуживается
		CONTACT             // передан обслуживающему серверу  
	}    type;     // тип элемента списка подключений 

	enum ST {               // состояние обслуживающего сервера  
		WORK,               // идет обмен данными с клиентом
		ABORT,              // обслуживающий сервер завершился ненормально 
		TIMEOUT,            // обслуживающий сервер завершился по времени 
		FINISH              // обслуживающий сервер завершился  нормально 
	}      sthread; // состояние  обслуживающего сервера (потока)

	SOCKET      s;         // сокет для обмена данными с клиентом
	SOCKADDR_IN prms;      // параметры  сокета 
	int         lprms;     // длина prms 
	HANDLE      hthread;   // handle потока (или процесса) 
	HANDLE      htimer;    // handle таймера
	bool        TimerOff;  // Метка срабатывания таймера
	bool        CloseConn; // Метка завершения обслуживания

	char msg[50];           // сообщение 
	char srvname[15];       //  наименование обслуживающего сервера 

	HANDLE hAcceptServer;// Handle обслуживающего потока

	Contact(TE t = EMPTY, const char* namesrv = "") // конструктор 
	{
		memset(&prms, 0, sizeof(SOCKADDR_IN));
		lprms = sizeof(SOCKADDR_IN);// Размер сокета
		type = t;
		strcpy_s(srvname, namesrv);
		msg[0] = 0;
		CloseConn = false;
		TimerOff = false;
	};

	void SetST(ST sth, const char* m = "") {
		sthread = sth;
		strcpy_s(msg, m);
	}
};
typedef list<Contact> ListContact;
// список подключений  
ListContact Contacts;
#pragma endregion

// Асинхронная функция срабатывания таймера
void CALLBACK ASWTimer(LPVOID Lprm, DWORD, DWORD) {
	Contact* client = (Contact*)Lprm;
	client->TimerOff = true;
	client->sthread = Contact::TIMEOUT;
	SYSTEMTIME stt;
	GetLocalTime(&stt);
	printf("%d.%d.%d %d:%02d Timeout ", stt.wDay, stt.wMonth, stt.wYear, stt.wHour, stt.wMinute);
	std::cout << std::endl << client->srvname << ";" << std::endl;
}

// Асинхронная функция запуска обслуживающего потока
void CALLBACK ASStartMessage(DWORD Lprm) {
	Contact* client = (Contact*)Lprm;
	char* sn = client->srvname;
	SYSTEMTIME stt;
	GetLocalTime(&stt);
	printf("%d.%d.%d %d:%02d ", stt.wDay, stt.wMonth, stt.wYear, stt.wHour, stt.wMinute);
	std::cout << std::endl << sn << " started;" << std::endl;
}

// Асинхронная функция завершения обслуживающего потока
void CALLBACK ASFinishMessage(DWORD Lprm) {
	Contact* client = (Contact*)Lprm;
	char* sn = client->srvname;
	SYSTEMTIME stt;
	GetLocalTime(&stt);
	printf("%d.%d.%d %d:%02d ", stt.wDay, stt.wMonth, stt.wYear, stt.wHour, stt.wMinute);
	std::cout << std::endl << sn << " stoped;" << std::endl;
}

#pragma region Error
string  GetErrorMsgText(int code) {
	string msgText;
	switch (code) {
	case WSAEINTR:                  msgText = "WSAEINTR";               break;
	case WSAEACCES:                 msgText = "WSAEACCES";              break;
	case WSAEFAULT:                 msgText = "WSAEFAULT";              break;
	case WSAEINVAL:                 msgText = "WSAEINVAL";              break;
	case WSAEMFILE:                 msgText = "WSAEMFILE";              break;
	case WSAEWOULDBLOCK:            msgText = "WSAEWOULDBLOCK";         break;
	case WSAEINPROGRESS:            msgText = "WSAEINPROGRESS";         break;
	case WSAEALREADY:               msgText = "WSAEALREADY";            break;
	case WSAENOTSOCK:               msgText = "WSAENOTSOCK";            break;
	case WSAEDESTADDRREQ:           msgText = "WSAEDESTADDRREQ";        break;
	case WSAEMSGSIZE:               msgText = "WSAEMSGSIZE";            break;
	case WSAEPROTOTYPE:             msgText = "WSAEPROTOTYPE";          break;
	case WSAENOPROTOOPT:            msgText = "WSAENOPROTOOPT";         break;
	case WSAEPROTONOSUPPORT:        msgText = "WSAEPROTONOSUPPORT";     break;
	case WSAESOCKTNOSUPPORT:        msgText = "WSAESOCKTNOSUPPORT";     break;
	case WSAEOPNOTSUPP:             msgText = "WSAEOPNOTSUPP";          break;
	case WSAEPFNOSUPPORT:           msgText = "WSAEPFNOSUPPORT";        break;
	case WSAEAFNOSUPPORT:           msgText = "WSAEAFNOSUPPORT";        break;
	case WSAEADDRINUSE:             msgText = "WSAEADDRINUSE";          break;
	case WSAEADDRNOTAVAIL:          msgText = "WSAEADDRNOTAVAIL";       break;
	case WSAENETDOWN:               msgText = "WSAENETDOWN";            break;
	case WSAENETUNREACH:            msgText = "WSAENETUNREACH";         break;
	case WSAENETRESET:              msgText = "WSAENETRESET";           break;
	case WSAECONNABORTED:           msgText = "WSAECONNABORTED";        break;
	case WSAECONNRESET:             msgText = "WSAECONNRESET";          break;
	case WSAENOBUFS:                msgText = "WSAENOBUFS";             break;
	case WSAEISCONN:                msgText = "WSAEISCONN";             break;
	case WSAENOTCONN:               msgText = "WSAENOTCONN";            break;
	case WSAESHUTDOWN:              msgText = "WSAESHUTDOWN";           break;
	case WSAETIMEDOUT:              msgText = "WSAETIMEDOUT";           break;
	case WSAECONNREFUSED:           msgText = "WSAECONNREFUSED";        break;
	case WSAEHOSTDOWN:              msgText = "WSAEHOSTDOWN";           break;
	case WSAEHOSTUNREACH:           msgText = "WSAEHOSTUNREACH";        break;
	case WSAEPROCLIM:               msgText = "WSAEPROCLIM";            break;
	case WSASYSNOTREADY:            msgText = "WSASYSNOTREADY";         break;
	case WSAVERNOTSUPPORTED:        msgText = "WSAVERNOTSUPPORTED";     break;
	case WSANOTINITIALISED:         msgText = "WSANOTINITIALISED";      break;
	case WSAEDISCON:                msgText = "WSAEDISCON";             break;
	case WSATYPE_NOT_FOUND:         msgText = "WSATYPE_NOT_FOUND";      break;
	case WSAHOST_NOT_FOUND:         msgText = "WSAHOST_NOT_FOUND";      break;
	case WSATRY_AGAIN:              msgText = "WSATRY_AGAIN";           break;
	case WSANO_RECOVERY:            msgText = "WSANO_RECOVERY";         break;
	case WSANO_DATA:                msgText = "WSANO_DATA";             break;
	case WSA_INVALID_HANDLE:		 msgText = "WSA_INVALID_HANDLE";    break;
	case WSA_INVALID_PARAMETER:		msgText = "WSA_INVALID_PARAMETER";  break;
	case WSA_IO_INCOMPLETE:			msgText = "WSA_IO_INCOMPLETE";      break;
	case WSA_IO_PENDING:			msgText = "WSA_IO_PENDING";         break;
	case WSA_NOT_ENOUGH_MEMORY:		msgText = "WSA_NOT_ENOUGH_MEMORY";  break;
	case WSA_OPERATION_ABORTED:		msgText = "WSA_OPERATION_ABORTED";  break;
	case WSASYSCALLFAILURE:         msgText = "WSASYSCALLFAILURE";      break;
	default:						msgText = "***ERROR***";			break;
	};
	return msgText;
}
string  SetErrorMsgText(string msgText, int code) {
	return  msgText + GetErrorMsgText(code);
};
#pragma endregion

