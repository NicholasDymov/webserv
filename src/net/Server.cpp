#include "net/Server.hpp"
#include "net/Poller.hpp"
#include "net/Socket.hpp"
#include <unistd.h>

namespace net {

Server::Server(std::time_t timeoutSec) : timeoutSec(timeoutSec) {}

Server::~Server() {}

bool Server::addListener(const std::string &host, int port) {
	int fd = createListeningSocket(host, port);

	std::pair<std::set<int>::iterator, bool> res = listenFds.insert(fd);
	if (!res.second) {
		::close(fd);
		return false;
	}

	if (!poller.add(fd, EV_READ)) {
		listenFds.erase(res.first);
		::close(fd);
		return false;
	}

	return true;
}

void Server::run() {}

void Server::requestStop() {}

} // namespace net
