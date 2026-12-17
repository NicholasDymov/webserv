#include "net/Socket.hpp"
#include "utils/StringUtils.hpp"
#include <cstring>
#include <fcntl.h>
#include <iostream>
#include <netdb.h>
#include <string>
#include <sys/socket.h>
#include <unistd.h>

namespace net {

bool setNonBlocking(int fd) {
	if (fd < 0) return false;
	return ::fcntl(fd, F_SETFL, O_NONBLOCK) != -1;
}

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

	int status = ::getaddrinfo(
			host.empty() ? NULL : host.c_str(),
			portStr.c_str(),
			&hints,
			&result
	);

	if (status != 0) {
		std::cerr << "getaddrinfo: " << ::gai_strerror(status) << '\n';
		return -1;
	}

	int fd	= -1;
	int opt = 1;
	for (struct addrinfo *rp = result; rp != NULL; rp = rp->ai_next) {
		fd = ::socket(rp->ai_family, rp->ai_socktype, rp->ai_protocol);
		if (fd == -1) continue;

		if (::setsockopt(fd, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt)) == -1 ||
				::bind(fd, rp->ai_addr, rp->ai_addrlen) == -1) {
			::close(fd);
			fd = -1;
			continue;
		}

		break; // successfully created a socket
	}
	::freeaddrinfo(result);
	if (fd == -1) return -1;

	if (!setNonBlocking(fd) || ::listen(fd, SOMAXCONN) == -1) {
		::close(fd);
		return -1;
	}
	return fd;
}

int acceptClient(int listenfd) {
	if (listenfd < 0) return -1;

	int clientfd = ::accept(listenfd, NULL, NULL);
	if (clientfd == -1) return -1;

	if (!setNonBlocking(clientfd)) {
		::close(clientfd);
		return -1;
	}

	return clientfd;
}

} // namespace net
