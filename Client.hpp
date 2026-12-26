#ifndef CLIENT_HPP
#define CLIENT_HPP

#include "Config.hpp"
#include "Parser.hpp"
#include <ctime>
#include <netinet/in.h>
#include <string>

#define MAX_HEAD_SIZE 8192

enum Status
{
    COMPLETE,
    INCOMPLETE,
    PARSEERR,
    CONNERR
};

class Client
{
  public:
    Client(int fd, serverBlock *sb, in_port_t portNum);
    ~Client();

    int getFd() const;
    const std::string &getResponse();
    size_t getSizeRes() const;
    ssize_t getBytesSent() const;
    time_t getTime() const;
    bool getConnection() const;

    void setbyteSent(ssize_t res);
    void doAction();

    bool saveData(ssize_t size, const char *rawData);
    int parse();

  private:
    Client();
    Client(const Client &other);
    Client &operator=(const Client &other);

    const int _fd;
    const serverBlock *_sb;
    const in_port_t _portNum;
    std::string _buf;
    // Parser _parser;
    std::string _response;
    size_t _sizeRes;
    ssize_t _bytesSent;
    time_t _action;
    bool _connection;
};

#endif