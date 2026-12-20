#ifndef LISTENSOCK_HPP
#define LISTENSOCK_HPP

#include <netinet/in.h>

#define LISTEN_BACKLOG 50

class ListenSock
{
  public:
    ListenSock(const in_port_t port, const in_addr_t addr);
    ~ListenSock();
    void build();

    const int getFd() const;

  private:
    ListenSock();
    ListenSock(const ListenSock &other);
    ListenSock &operator=(const ListenSock &other);

    int _fd;
    const in_addr_t _interface;
    const in_port_t _port;
};

#endif
