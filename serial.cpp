#include "serial.hpp"
#include <iostream>

#ifdef _WIN32
#include <windows.h>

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

#else
#include <fcntl.h>
#include <unistd.h>
#include <termios.h>
#include <poll.h>
#include <cerrno>

static int fd = -1;

bool open_port(const std::string& name) {
    fd = open(name.c_str(), O_RDWR | O_NOCTTY | O_NONBLOCK);
    if (fd < 0) return false;
    termios tty{};
    if (tcgetattr(fd, &tty) != 0) { close_port(); return false; }
    cfmakeraw(&tty);
    cfsetispeed(&tty, B9600);
    cfsetospeed(&tty, B9600);
    tty.c_cflag &= ~(CSIZE | PARENB | CSTOPB);
    tty.c_cflag |= CS8 | CLOCAL | CREAD;
#ifdef CRTSCTS
    tty.c_cflag &= ~CRTSCTS;
#endif
    tty.c_iflag &= ~(IXON | IXOFF | IXANY);
    tty.c_cc[VMIN] = 0;
    tty.c_cc[VTIME] = 0;
    if (tcsetattr(fd, TCSANOW, &tty) != 0) { close_port(); return false; }
    return true;
}

int read_port(char* buf, int capacity) {
    if (fd < 0) return -1;
    pollfd item{fd, POLLIN, 0};
    int r = poll(&item, 1, 200);
    if (r < 0) return errno == EINTR ? 0 : -1;
    if (r == 0) return 0;
    if (item.revents & (POLLERR | POLLHUP | POLLNVAL)) return -1;
    if (!(item.revents & POLLIN)) return 0;
    ssize_t n = read(fd, buf, capacity);
    if (n < 0 && (errno == EAGAIN || errno == EINTR)) return 0;
    return (int)n;
}

bool write_all(const char* buf, int size) {
    if (fd < 0) return false;
    int off = 0;
    while (off < size) {
        ssize_t w = write(fd, buf + off, size - off);
        if (w > 0) { off += (int)w; continue; }
        if (w < 0 && errno == EINTR) continue;
        if (w < 0 && (errno == EAGAIN || errno == EWOULDBLOCK)) {
            pollfd p{fd, POLLOUT, 0};
            int r = poll(&p, 1, 200);
            if (r > 0) continue;
            if (r == 0) return false;
            if (errno == EINTR) continue;
            return false;
        }
        return false;
    }
    return true;
}

void close_port() {
    if (fd >= 0) { close(fd); fd = -1; }
}
#endif