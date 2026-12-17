#include "net/Connection.hpp"
#include <ctime>
#include <sys/socket.h>

namespace net {

Connection::Connection() :
		fd(-1),
		listenFd(-1),
		writeOffset(0),
		lastActivity(std::time(NULL)),
		closeAfterWrite(false) {}

Connection::Connection(int fd, int listenfd) :
		fd(fd),
		listenFd(listenfd),
		writeOffset(0),
		lastActivity(std::time(NULL)),
		closeAfterWrite(false) {}

Connection::~Connection() {}

ssize_t Connection::readFromSocket() {
	char	buf[bufSize];
	ssize_t cnt = ::recv(fd, buf, sizeof(buf), 0);
	if (cnt > 0) {
		try {
			readBuf.append(buf, cnt);
			lastActivity = std::time(NULL);
		} catch (...) {
			return -1;
		}
	}
	return cnt;
}

ssize_t Connection::writeToSocket() {
	if (writeOffset >= writeBuf.size()) return 0;

	ssize_t cnt = ::send(
			fd,
			writeBuf.data() + writeOffset,
			writeBuf.size() - writeOffset,
			0
	);
	if (cnt > 0) {
		writeOffset += cnt;
		lastActivity = std::time(NULL);
		if (writeOffset == writeBuf.size()) {
			writeBuf.clear();
			writeOffset = 0;
		}
	}
	return cnt;
}

bool Connection::queueWrite(const std::string &data) {
	try {
		writeBuf.append(data);
	} catch (...) {
		return false;
	}
	return true;
}

bool Connection::hasPendingWrite() const {
	return writeOffset < writeBuf.size();
}

bool Connection::isTimedOut(std::time_t now, std::time_t timeoutSec) const {
	return lastActivity + timeoutSec <= now;
}

bool Connection::shouldCloseAfterWrite() const {
	return closeAfterWrite;
}

void Connection::setCloseAfterWrite(bool close) {
	closeAfterWrite = close;
}

int Connection::getFd() const {
	return fd;
}

int Connection::getListenFd() const {
	return listenFd;
}

std::string &Connection::getReadBuf() {
	return readBuf;
}

const std::string &Connection::getReadBuf() const {
	return readBuf;
}

} // namespace net
