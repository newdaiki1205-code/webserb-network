#include "Server.hpp"
#include "Client.hpp"
#include <cerrno>
#include <csignal>
#include <cstring>
#include <ctime>
#include <fcntl.h>
#include <iostream>
#include <netdb.h>
#include <netinet/in.h>
#include <stdexcept>
#include <sys/epoll.h>
#include <sys/socket.h>
#include <sys/types.h>
#include <unistd.h>

#define MAX_EVENTS 10
#define BUF_SIZE 4096
#define TIMEOUT 60
#define TIME_LISTEN_BLOCK 1

typedef std::pair<std::string, std::string> IP_Port;

/* -------------------------------------------------------------------------- */
/*                          Constructor & Destructor                          */
/* -------------------------------------------------------------------------- */
Server::Server()
    : _epollFd(-1), _fdFull(false), _timePoseStart(0), _waitingTime(1000)
{
}

Server::~Server()
{
    std::vector<ListenSock *>::iterator it;
    std::map<int, Client *>::iterator cit;

    for (it = _listenSocks.begin(); it != _listenSocks.end(); ++it)
    {
        delete *it;
    }
    for (cit = _clients.begin(); cit != _clients.end(); ++cit)
    {
        delete (*cit).second;
    }
    if (_epollFd != -1)
        close(_epollFd);
}

/* -------------------------------------------------------------------------- */
/*                          Helper Functions                                  */
/* -------------------------------------------------------------------------- */

static struct addrinfo *doGetAddrInfo(const std::string &strIP,
                                      const std::string &strPort)
{
    struct addrinfo hints;
    struct addrinfo *res;
    const char *interface = strIP.empty() ? NULL : strIP.c_str();

    memset(&hints, 0, sizeof(hints));
    hints.ai_family = AF_INET;
    hints.ai_socktype = SOCK_STREAM;
    hints.ai_flags = AI_PASSIVE;

    int err = getaddrinfo(interface, strPort.c_str(), &hints, &res);
    if (err)
        throw std::runtime_error(strIP + ":" + strPort +
                                 "; getaddrinfo():" + gai_strerror(err));
    return res;
}

static bool checkDup(const IP_Site &innerMap, in_addr_t target)
{
    if (innerMap.find(target) == innerMap.end())
        return false;
    return true;
}

static bool isListenSock(const std::vector<ListenSock *> &listens, int target)
{
    std::vector<ListenSock *>::const_iterator it;

    for (it = listens.begin(); it != listens.end(); ++it)
    {
        if ((*it)->getFd() == target)
            return true;
    }
    return false;
}

static bool setNonBlock(int fd)
{
    int err;

    if (fcntl(fd, F_SETFL, O_NONBLOCK) == -1 ||
        fcntl(fd, F_SETFD, FD_CLOEXEC) == -1)
    {
        err = errno;
        std::cerr << "Failure in fcntl():" << strerror(err) << std::endl;
        return false;
    }
    return true;
}

static sockaddr_in getSockName(int fd)
{
    int err;
    struct sockaddr_in addr;
    socklen_t addrSize = sizeof(addr);

    if (getsockname(fd, (struct sockaddr *)&addr, &addrSize) == -1)
    {
        err = errno;
        throw std::runtime_error(std::string("Failure in getsockname():") +
                                 strerror(err));
    }
    return addr;
}

static Client *genClient(IP_Site &inMap, sockaddr_in info, int fd)
{
    IP_Site::iterator it = inMap.find(info.sin_addr.s_addr);
    if (it != inMap.end())
        return (new Client(fd, it->second, info.sin_port));
    else
    {
        it = inMap.find(0);
        if (it != inMap.end())
            return (new Client(fd, it->second, info.sin_port));
    }
    throw std::runtime_error(std::string("Failure in genClient()"));
}

/* -------------------------------------------------------------------------- */
/*                             Signal Handler                                 */
/* -------------------------------------------------------------------------- */

static volatile sig_atomic_t sigSwitch = 0;

static void signalHandler(int)
{
    sigSwitch = 1;
}

/* -------------------------------------------------------------------------- */
/*                           Server Initialization                            */
/* -------------------------------------------------------------------------- */

void Server::servInit(const Config &config)
{
    std::signal(SIGINT, signalHandler);
    std::signal(SIGPIPE, SIG_IGN);
    prepPortTab(config);
    prepListen();
    prepEpoll();
}

void Server::prepPortTab(const Config &config)
{
    const std::vector<serverBlock *> &file = config.getInfo();
    std::vector<serverBlock *>::const_iterator fit;
    std::vector<IP_Port>::const_iterator sit;

    for (fit = file.begin(); fit != file.end(); ++fit)
    {
        for (sit = (*fit)->_listen.begin(); sit != (*fit)->_listen.end(); ++sit)
        {
            serverBlock *tmpSB = *fit;
            std::string strIP = (*sit).first;
            std::string strPort = (*sit).second;
            struct addrinfo *res;
            res = doGetAddrInfo(strIP, strPort);
            struct sockaddr_in *ipv4 = (struct sockaddr_in *)res->ai_addr;
            const in_addr_t tmpAddr = ipv4->sin_addr.s_addr;
            const in_port_t tmpPort = ipv4->sin_port;
            freeaddrinfo(res);
            if (!checkDup(_portTab[tmpPort], tmpAddr))
                _portTab[tmpPort][tmpAddr] = tmpSB;
        }
    }
}

void Server::prepListen()
{
    std::map<in_port_t, IP_Site>::const_iterator outMap;
    IP_Site::const_iterator inMap;

    for (outMap = _portTab.begin(); outMap != _portTab.end(); ++outMap)
    {
        for (inMap = (*outMap).second.begin(); inMap != (*outMap).second.end();
             ++inMap)
        {
            const in_port_t tmpPort = (*outMap).first;
            const in_addr_t tmpAddr = (*inMap).first;
            ListenSock *tmp = new ListenSock(tmpPort, tmpAddr);
            try
            {
                tmp->build();
                _listenSocks.push_back(tmp);
            }
            catch (const std::exception &e)
            {
                delete tmp;
                throw;
            }
            if (!tmpAddr)
                break;
        }
    }
    if (_listenSocks.empty())
        throw std::runtime_error("No socket created.");
}

void Server::prepEpoll()
{
    int fd, err;
    std::vector<ListenSock *>::const_iterator it;

    if ((fd = epoll_create(1)) < 0)
    {
        err = errno;
        throw std::runtime_error(std::string("epoll_create():") +
                                 strerror(err));
    }
    _epollFd = fd;
    if (fcntl(_epollFd, F_SETFD, FD_CLOEXEC) == -1)
    {
        err = errno;
        throw std::runtime_error(std::string("fcntl():") + strerror(err));
    }
    for (it = _listenSocks.begin(); it != _listenSocks.end(); ++it)
    {
        if (!epollRegister((*it)->getFd(), EPOLL_CTL_ADD, EPOLLIN))
            throw std::runtime_error("Error in prepEpoll()");
    }
}

/* -------------------------------------------------------------------------- */
/*                                 Event Loop                                 */
/* -------------------------------------------------------------------------- */

void Server::eventLoop()
{
    int numReadyFds, err;
    struct epoll_event events[MAX_EVENTS];
    while (!sigSwitch)
    {
        if (_fdFull)
            smartAlarm();
        numReadyFds = epoll_wait(_epollFd, events, MAX_EVENTS, _waitingTime);
        if (numReadyFds == -1)
        {
            err = errno;
            if (err != EINTR)
                throw std::runtime_error(std::string("epoll_wait():") +
                                         strerror(err));
        }
        for (int i = 0; i < numReadyFds; ++i)
        {
            int waitingFd = events[i].data.fd;
            uint32_t waitingEvent = events[i].events;
            if (isListenSock(_listenSocks, waitingFd))
            {
                if (!_fdFull)
                    acceptNewClient(waitingFd);
            }
            else
            {
                try
                {
                    if (_clients.find(waitingFd) != _clients.end())
                        useFd(_clients[waitingFd], waitingEvent);
                }
                catch (const std::exception &e)
                {
                    std::cerr << "Error: " << e.what() << std::endl;
                    cleanClient(_clients[waitingFd]);
                }
            }
        }
        checkTimeout();
    }
}

void Server::acceptNewClient(int waitingFd)
{
    int err;
    struct sockaddr_in info;

    int tmpFd = accept(waitingFd, NULL, NULL);
    if (tmpFd == -1)
    {
        err = errno;
        std::cerr << "Failure in accept():" << strerror(err) << std::endl;
        sleepListen();
        return;
    }
    if (!setNonBlock(tmpFd) || !epollRegister(tmpFd, EPOLL_CTL_ADD, EPOLLIN))
    {
        close(tmpFd);
        return;
    }
    try
    {
        info = getSockName(tmpFd);
        Client *tmp = genClient(_portTab[info.sin_port], info, tmpFd);
        try
        {
            makeTimestamp(tmp);
            _clients[tmpFd] = tmp;
        }
        catch (const std::exception &e)
        {
            _timestamp.erase(std::make_pair(tmp->getTime(), tmp->getFd()));
            delete tmp;
            std::cerr << "Error in acceptNewClient():" << e.what() << std::endl;
        }
    }
    catch (const std::exception &e)
    {
        close(tmpFd);
        std::cerr << "Error in acceptNewClient():" << e.what() << std::endl;
    }
}

void Server::useFd(Client *target, uint32_t waitingEvent)
{
    int status;

    if (waitingEvent & (EPOLLERR | EPOLLHUP))
    {
        std::cerr << "Connection is closed" << std::endl;
        cleanClient(target);
    }
    else if (waitingEvent & EPOLLIN)
    {
        status = readRequest(target);
        if (status == COMPLETE || status == PARSEERR)
        {
            if (!epollRegister(target->getFd(), EPOLL_CTL_MOD, EPOLLOUT))
                cleanClient(target);
        }
    }
    else
    {
        status = sendResponse(target);
        if (status == COMPLETE)
        {
            if (!target->getConnection())
                cleanClient(target);
            else if (target->parse() == INCOMPLETE)
            {
                if (!epollRegister(target->getFd(), EPOLL_CTL_MOD, EPOLLIN))
                    cleanClient(target);
            }
        }
    }
}

bool Server::epollRegister(int fd, int option, uint32_t event)
{
    int err;
    struct epoll_event ev;

    memset(&ev, 0, sizeof(ev));
    ev.events = event;
    ev.data.fd = fd;
    if (epoll_ctl(_epollFd, option, fd, &ev) == -1)
    {
        err = errno;
        std::cerr << "Failure in epoll_ctl():" << strerror(err) << std::endl;
        return false;
    }
    return true;
}

void Server::cleanClient(Client *target)
{
    int err;
    Time_Fd tmp(target->getTime(), target->getFd());

    if (epoll_ctl(_epollFd, EPOLL_CTL_DEL, target->getFd(), NULL) == -1)
    {
        err = errno;
        std::cerr << "Error in epoll_ctl():" << strerror(err) << std::endl;
    }
    _timestamp.erase(tmp);
    _clients.erase(_clients.find(target->getFd()));
    delete target;
}

int Server::readRequest(Client *target)
{
    char buf[BUF_SIZE];
    ssize_t size;

    size = recv(target->getFd(), buf, sizeof(buf), 0);
    if (size < 1)
    {
        cleanClient(target);
        return CONNERR;
    }
    makeTimestamp(target);
    if (!target->saveData(size, buf))

        return PARSEERR;
    return (target->parse());
}

int Server::sendResponse(Client *target)
{
    int fd = target->getFd();
    const char *msg = target->getResponse().c_str();
    ssize_t len = static_cast<ssize_t>(target->getSizeRes());
    ssize_t size;
    ssize_t pos = target->getBytesSent();

    size = send(fd, &msg[pos], len - pos, 0);
    if (size < 1)
    {
        cleanClient(target);
        return CONNERR;
    }
    makeTimestamp(target);
    if (size == len - pos)
        return COMPLETE;
    target->setbyteSent(size);
    return INCOMPLETE;
}

void Server::checkTimeout()
{
    time_t now = time(NULL);
    Client *tmp;

    while (!_timestamp.empty())
    {
        time_t target = _timestamp.begin()->first.first;
        if (now < target + TIMEOUT)
            break;
        tmp = _timestamp.begin()->second;
        cleanClient(tmp);
    }
    if (_timestamp.empty() || _fdFull)
        _waitingTime = 1000;
    else
        _waitingTime =
            static_cast<int>(_timestamp.begin()->first.first + TIMEOUT - now) *
            1000;
}

void Server::smartAlarm()
{
    time_t now = time(NULL);

    if (difftime(now, _timePoseStart) > TIME_LISTEN_BLOCK)
    {
        _fdFull = false;
        std::vector<ListenSock *>::const_iterator it;
        for (it = _listenSocks.begin(); it != _listenSocks.end(); ++it)
        {
            epollRegister((*it)->getFd(), EPOLL_CTL_MOD, EPOLLIN);
        }
    }
}

void Server::sleepListen()
{
    _timePoseStart = time(NULL);
    _fdFull = true;
    std::vector<ListenSock *>::iterator it;
    for (it = _listenSocks.begin(); it != _listenSocks.end(); ++it)
    {
        epollRegister((*it)->getFd(), EPOLL_CTL_MOD, 0);
    }
}

void Server::makeTimestamp(Client *target)
{
    Time_Fd oldTime(target->getTime(), target->getFd());
    if (_timestamp.find(oldTime) != _timestamp.end())
        _timestamp.erase(oldTime);
    target->doAction();
    Time_Fd newTime(target->getTime(), target->getFd());
    _timestamp[newTime] = target;
}