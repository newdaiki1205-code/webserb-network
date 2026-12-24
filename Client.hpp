#ifndef CLIENT_HPP
#define CLIENT_HPP

#include "Config.hpp"
#include <netinet/in.h>
#include <string>

class Client
{
  public:
    Client(int fd, serverBlock *sb, in_port_t portNum);
    ~Client();

    int getFd() const;
    void saveData(ssize_t size, const char *rawData);

  private:
    Client();
    Client(const Client &other);
    Client &operator=(const Client &other);

    const int _fd;
    const serverBlock *_sb;
    const in_port_t _portNum;
    std::string _buf;
};

#endif