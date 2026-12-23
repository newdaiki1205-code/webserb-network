#include "ListenSock.hpp"
#include <cerrno>
#include <cstring>
#include <netdb.h>
#include <sstream>
#include <stdexcept>
#include <sys/socket.h>
#include <sys/types.h>
#include <unistd.h>

ListenSock::ListenSock(const in_port_t port, const in_addr_t addr)
    : _fd(-1), _interface(addr), _port(port)
{
}

ListenSock::~ListenSock()
{
    if (_fd != -1)
        close(_fd);
}

int ListenSock::getFd() const
{
    return _fd;
}

static std::string convertAdress(in_addr_t ip)
{
    std::ostringstream os;
    in_addr_t base = ntohl(ip);
    in_addr_t sub;
    for (int i = 3; i >= 0; i--)
    {
        sub = (base >> 8 * i) & 0xFF;
        os << sub;
        if (i != 0)
            os << ".";
    }
    return os.str();
}

static std::string convertPort(in_port_t port)
{
    std::ostringstream os;
    os << ntohs(port);
    return os.str();
}

void ListenSock::build()
{
    struct sockaddr_in hints;
    int err = 0, reuse = 1, fd = -1;
    std::string ipPair = convertAdress(_interface) + ":" + convertPort(_port);

    memset(&hints, 0, sizeof(hints));
    hints.sin_family = AF_INET;
    hints.sin_port = _port;
    hints.sin_addr.s_addr = _interface;

    if ((fd = socket(hints.sin_family,
                     SOCK_STREAM | SOCK_NONBLOCK | SOCK_CLOEXEC, 0)) < 0)
        throw std::runtime_error(ipPair + "; socket():" + strerror(errno));
    if (setsockopt(fd, SOL_SOCKET, SO_REUSEADDR, &reuse, sizeof(int)) < 0)
    {
        err = errno;
        close(fd);
        throw std::runtime_error(ipPair + "; setsockopt():" + strerror(err));
    }
    if (bind(fd, (struct sockaddr *)&hints, sizeof hints) != 0)
    {
        err = errno;
        close(fd);
        throw std::runtime_error(ipPair + "; bind():" + strerror(err));
    }
    if (listen(fd, LISTEN_BACKLOG) != 0)
    {
        err = errno;
        close(fd);
        throw std::runtime_error(ipPair + "; listen():" + strerror(err));
    }
    _fd = fd;
}
