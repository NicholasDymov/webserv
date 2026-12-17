#ifndef CONNECTION_HPP
#define CONNECTION_HPP

#include <cstddef>
#include <ctime>
#include <string>
#include <sys/types.h>

namespace net {

class Connection {
  public:
	Connection();
	explicit Connection(int fd, int listenfd = -1);
	~Connection();

	ssize_t readFromSocket();
	ssize_t writeToSocket();

	bool queueWrite(const std::string &data);
	bool hasPendingWrite() const;
	bool isTimedOut(std::time_t now, std::time_t timeoutSec) const;
	bool shouldCloseAfterWrite() const;
	void setCloseAfterWrite(bool close);

	int getFd() const;
	int getListenFd() const;

	std::string		  &getReadBuf();
	const std::string &getReadBuf() const;

  private:
	int			fd;
	int			listenFd;
	std::string readBuf;
	std::string writeBuf;
	std::size_t writeOffset;
	std::time_t lastActivity;
	bool		closeAfterWrite;

	static const std::size_t bufSize = 1 << 12;
};

} // namespace net
#endif
