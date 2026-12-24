#include "Client.hpp"
#include <unistd.h>

Client::Client(int fd, serverBlock *sb, in_port_t portNum)
    : _fd(fd), _sb(sb), _portNum(portNum)
{
}

Client::~Client()
{
    if (_fd != -1)
        close(_fd);
}

int Client::getFd() const
{
    return _fd;
}

void Client::saveData(int size, char *rawData)
{
    _buf.append(rawData, size);
}