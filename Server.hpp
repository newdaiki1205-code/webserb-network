#ifndef SERVER_HPP
#define SERVER_HPP

#include "Client.hpp"
#include "Config.hpp"
#include "ListenSock.hpp"
#include "Parser.hpp"
#include <map>
#include <vector>

typedef std::map<in_addr_t, serverBlock *> IP_Site;
typedef std::pair<time_t, int> Time_Fd;

class Server
{
  public:
    Server();
    ~Server();
    void servInit(const Config &config);
    void eventLoop();

  private:
    Server(const Server &other);
    Server &operator=(const Server &other);

    std::vector<ListenSock *> _listenSocks;
    std::map<int, Client *> _clients;
    std::map<in_port_t, IP_Site> _portTab;
    int _epollFd;
    bool _fdFull;
    time_t _timePoseStart;
    std::map<Time_Fd, Client *> _timestamp;
    int _waitingTime;

    void prepPortTab(const Config &);
    void prepListen();
    void prepEpoll();
    void acceptNewClient(int waitingFd);
    bool epollRegister(int fd, int option, uint32_t event);
    void useFd(Client *, uint32_t);
    int readRequest(Client *);
    void cleanClient(Client *);
    int sendResponse(Client *);
    void checkTimeout();
    void smartAlarm();
    void sleepListen();
    void makeTimestamp(Client *);
};

#endif
