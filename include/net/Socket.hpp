#include <string>

namespace net {

int createListeningSocket(const std::string &host, int port);
int acceptClient(int listenfd);

} // namespace net
