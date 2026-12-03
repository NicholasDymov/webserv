#include "utils/StringUtils.hpp"
#include <asm-generic/socket.h>
#include <cstring>
#include <fcntl.h>
#include <iostream>
#include <netdb.h>
#include <string>
#include <sys/socket.h>
#include <unistd.h>

namespace net {

int createListeningSocket(const std::string &host, int port) {
	if (port < 1 || port > 65535) return -1;

	std::string portStr;
	if (!utils::tryToString(port, portStr)) return -1;

	struct addrinfo hints;
	std::memset(&hints, 0, sizeof(struct addrinfo));
	hints.ai_family	  = AF_INET;
	hints.ai_socktype = SOCK_STREAM;
	hints.ai_flags	  = AI_PASSIVE;

	struct addrinfo *result;

	int status = getaddrinfo(
			host.empty() ? NULL : host.c_str(),
			portStr.c_str(),
			&hints,
			&result
	);

	if (status != 0) {
		std::cerr << "getaddrinfo: " << gai_strerror(status) << '\n';
		return -1;
	}

	int socketFD = -1;
	int opt		 = 1;
	for (struct addrinfo *rp = result; rp != NULL; rp = rp->ai_next) {
		socketFD = ::socket(rp->ai_family, rp->ai_socktype, rp->ai_protocol);
		if (socketFD == -1) continue;

		if (setsockopt(socketFD, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt)) == -1)
			continue;
		if (bind(socketFD, rp->ai_addr, rp->ai_addrlen) == -1) continue;
		break;
	}
	freeaddrinfo(result);
	if (fcntl(socketFD, F_SETFL, O_NONBLOCK) != -1 ||
			listen(socketFD, SOMAXCONN) == -1) {
		::close(socketFD);
		return -1;
	}
	return socketFD;
}

int acceptClient(int listenfd) {}

} // namespace net
