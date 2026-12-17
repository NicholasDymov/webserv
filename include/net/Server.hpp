#ifndef SERVER_HPP
#define SERVER_HPP

#include "net/Connection.hpp"
#include "net/Poller.hpp"
#include <ctime>
#include <map>
#include <set>

namespace net {

class Server {
  public:
	explicit Server(std::time_t timeoutSec = 60);
	~Server();

	bool addListener(const std::string &host, int port);
	void run();

	static void requestStop();

  private:
	Server(Server &other);
	Server &operator=(Server &other);

	Poller					  poller;
	std::set<int>			  listenFds;
	std::map<int, Connection> connections;
	std::time_t				  timeoutSec;
};

} // namespace net

#endif
