#ifndef CONFIG_HPP
#define CONFIG_HPP

#include <string>
#include <utility>
#include <vector>

struct serverBlock {
        std::vector<std::pair<std::string, std::string> > _listen;
};

class Config
{
    public:
        Config();
        ~Config();

        const std::vector<serverBlock*>& getInfo() const;

    private:
        Config(const Config& other);
        Config& operator=(const Config& other);

        std::vector<serverBlock*> info;
};

#endif