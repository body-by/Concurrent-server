#pragma once
#include "Global.h"

DWORD WINAPI DateServer(LPVOID lParam) {
    DWORD rc = 0;
    Contact* client = (Contact*)lParam;

    char ibuf[50];
    char obuf[50] = "Close: finish;";

    QueueUserAPC(ASStartMessage, client->hAcceptServer, (DWORD)client);
    client->sthread = Contact::WORK;

    while (client->TimerOff == false) {
        if (recv(client->s, ibuf, sizeof(ibuf), 0) == SOCKET_ERROR) {
            if (WSAGetLastError() == WSAEWOULDBLOCK) {
                Sleep(100);
                continue;
            }
            break;
        }

        if (strcmp(ibuf, "Date") == 0) {
            SYSTEMTIME st;
            GetLocalTime(&st);

            sprintf_s(ibuf, "Date: %04d-%02d-%02d",
                st.wYear, st.wMonth, st.wDay);

            send(client->s, ibuf, sizeof(ibuf), 0);
        }
        else {
            break;
        }
    }

    if (!client->TimerOff) {
        CancelWaitableTimer(client->htimer);
        send(client->s, obuf, sizeof(obuf), 0);
        client->sthread = Contact::FINISH;
        QueueUserAPC(ASFinishMessage, client->hAcceptServer, (DWORD)client);
    }

    ExitThread(rc);
}

