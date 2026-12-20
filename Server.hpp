#ifndef SERVER_HPP
#define SERVER_HPP

#include "Config.hpp"
#include "ListenSock.hpp"
#include <map>
#include <set>
#include <vector>

typedef std::map<in_addr_t, serverBlock*> IP_Site;

class Server
{
    public:
        Server();
        ~Server();
        void prepListen();

    private:
        Server(const Server& other);
        Server& operator=(const Server& other);

        std::vector<ListenSock*> _listenSocks;
        std::map<in_port_t, IP_Site> portTab;

        void prepPortTab(const Config &);
};

#endif
