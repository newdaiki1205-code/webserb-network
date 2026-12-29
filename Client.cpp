#include "Client.hpp"
#include <iostream>
#include <unistd.h>

Client::Client(int fd, ServerBlock *sb, in_port_t portNum)
    : _fd(fd), _sb(sb), _portNum(portNum), _sizeRes(0), _bytesSent(0),
      _action(0), _connection(true)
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

bool Client::saveData(ssize_t size, const char *rawData)
{
    if (_buf.size() > MAX_HEAD_SIZE)
    {
        _buf.clear();
        _bytesSent = 0;
        _response = "Error\n";
        _sizeRes = _response.size();
        _connection = false;
        return false;
    }
    _buf.append(rawData, size);
    return true;
}

const std::string &Client::getResponse()
{
    return _response;
}

size_t Client::getSizeRes() const
{
    return _sizeRes;
}

void Client::setbyteSent(ssize_t res)
{
    _bytesSent += res;
}

ssize_t Client::getBytesSent() const
{
    return _bytesSent;
}

int Client::parse()
{
    size_t pos = _buf.find("\r\n\r\n");
    if (pos == std::string::npos)
        return INCOMPLETE;
    _buf.erase(0, pos + 4);
    _bytesSent = 0;
    _response = "Hello\n";
    _sizeRes = _response.size();
    return COMPLETE;
}

void Client::doAction()
{
    _action = time(NULL);
}

time_t Client::getTime() const
{
    return _action;
}

bool Client::getConnection() const
{
    return _connection;
}