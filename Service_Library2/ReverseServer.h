#pragma once
#include "Global.h"

DWORD WINAPI ReverseServer(LPVOID lParam) {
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

        if (strcmp(ibuf, "Reverse") == 0) {

            int len = strlen(ibuf);
            for (int i = 0; i < len / 2; i++) {
                char t = ibuf[i];
                ibuf[i] = ibuf[len - i - 1];
                ibuf[len - i - 1] = t;
            }

            char out[50];
            sprintf_s(out, "Reverse: %s", ibuf);

            send(client->s, out, strlen(out) + 1, 0);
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
