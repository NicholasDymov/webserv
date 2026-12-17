#ifndef SOCKET_HPP
#define SOCKET_HPP

#include <string>

namespace net {

bool setNonBlocking(int fd);
int	 createListeningSocket(const std::string &host, int port);
int	 acceptClient(int listenfd);

} // namespace net

#endif
