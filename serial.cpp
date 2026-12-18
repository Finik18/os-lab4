#include "serial.hpp"
#include <windows.h>
#include <iostream>

static HANDLE port = INVALID_HANDLE_VALUE;

bool open_port(const std::string& name) {
    std::string path = "\\\\.\\" + name;
    port = CreateFileA(path.c_str(),
                       GENERIC_READ | GENERIC_WRITE,
                       0, nullptr, OPEN_EXISTING, 0, nullptr);
    if (port == INVALID_HANDLE_VALUE) {
        std::cerr << "CreateFile failed: " << GetLastError() << "\n";
        return false;
    }

    DCB dcb{}; dcb.DCBlength = sizeof(dcb);
    if (!GetCommState(port, &dcb)) { close_port(); return false; }
    dcb.BaudRate = CBR_9600;
    dcb.ByteSize = 8;
    dcb.Parity   = NOPARITY;
    dcb.StopBits = ONESTOPBIT;
    dcb.fBinary  = TRUE;
    dcb.fParity  = FALSE;
    dcb.fOutxCtsFlow = FALSE;
    dcb.fOutxDsrFlow = FALSE;
    dcb.fDsrSensitivity = FALSE;
    dcb.fOutX = FALSE;
    dcb.fInX  = FALSE;
    dcb.fRtsControl = RTS_CONTROL_DISABLE;
    dcb.fDtrControl = DTR_CONTROL_DISABLE;
    dcb.fNull = FALSE;
    dcb.fAbortOnError = FALSE;
    if (!SetCommState(port, &dcb)) { close_port(); return false; }

    COMMTIMEOUTS tm{};
    tm.ReadIntervalTimeout       = MAXDWORD;
    tm.ReadTotalTimeoutConstant  = 200;
    tm.WriteTotalTimeoutConstant = 1000;
    if (!SetCommTimeouts(port, &tm)) { close_port(); return false; }
    return true;
}

int read_port(char* buf, int capacity) {
    if (port == INVALID_HANDLE_VALUE) return -1;
    DWORD n = 0;
    if (!ReadFile(port, buf, (DWORD)capacity, &n, nullptr)) {
        std::cerr << "ReadFile failed: " << GetLastError() << "\n";
        return -1;
    }
    return (int)n;
}

bool write_all(const char* buf, int size) {
    if (port == INVALID_HANDLE_VALUE) return false;
    int off = 0;
    while (off < size) {
        DWORD written = 0;
        if (!WriteFile(port, buf + off, (DWORD)(size - off), &written, nullptr)) {
            std::cerr << "WriteFile failed: " << GetLastError() << "\n";
            return false;
        }
        if (written == 0) return false;
        off += (int)written;
    }
    return true;
}

void close_port() {
    if (port != INVALID_HANDLE_VALUE) {
        CloseHandle(port);
        port = INVALID_HANDLE_VALUE;
    }
}