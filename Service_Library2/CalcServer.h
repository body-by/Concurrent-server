#pragma once
#include "Global.h"

DWORD WINAPI CalcServer(LPVOID lParam) {
    DWORD rc = 0;
    Contact* client = (Contact*)lParam;
    char ibuf[50], obuf[50] = "Close: finish;";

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

        // клиент присылает "Calc"
        if (strcmp(ibuf, "Calc") == 0) {
            const char msg[] = "Calc: simple service";
            send(client->s, msg, sizeof(msg), 0);
        }
        else break;
    }

    if (!client->TimerOff) {
        CancelWaitableTimer(client->htimer);
        send(client->s, obuf, sizeof(obuf), 0);
        client->sthread = Contact::FINISH;
        QueueUserAPC(ASFinishMessage, client->hAcceptServer, (DWORD)client);
    }

    ExitThread(rc);
}

