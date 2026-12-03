#include "net/Poller.hpp"
#include <cerrno>
#include <cstddef>
#include <map>
#include <poll.h>
#include <vector>

namespace {

unsigned int smearMask(unsigned int mask) {
	return 0u - (mask != 0u);
}

short toPollEvents(unsigned int events) {
	short pollEvent = 0;
	pollEvent |= POLLIN & smearMask(events & net::EV_READ);
	pollEvent |= POLLOUT & smearMask(events & net::EV_WRITE);
	return pollEvent;
}

unsigned int fromPollEvents(short revents) {
	unsigned int events = 0u;
	events |= net::EV_READ & smearMask(revents & POLLIN);
	events |= net::EV_WRITE & smearMask(revents & POLLOUT);
	events |= net::EV_ERROR & smearMask(revents & (POLLERR | POLLNVAL));
	events |= net::EV_HANGUP & smearMask(revents & POLLHUP);
	return events;
}

struct pollfd makePollFD(int fd, unsigned int events) {
	struct pollfd pfd;

	pfd.fd		= fd;
	pfd.events	= toPollEvents(events);
	pfd.revents = 0;

	return pfd;
}

} // namespace

namespace net {

struct Poller::Impl {
	std::vector<struct pollfd> fds;
	std::map<int, std::size_t> fdToIndex;
};

Poller::Poller() : impl(new Impl()) {}

Poller::~Poller() {
	delete impl;
}

bool Poller::add(int fd, unsigned int events) {
	if (fd < 0 || impl->fdToIndex.find(fd) != impl->fdToIndex.end()) {
		return false;
	}

	try {
		impl->fds.push_back(makePollFD(fd, events));
	} catch (...) {
		return false;
	}

	try {
		impl->fdToIndex[fd] = impl->fds.size() - 1;
	} catch (...) {
		impl->fds.pop_back();
		return false;
	}

	return true;
}

bool Poller::modify(int fd, unsigned int events) {
	if (fd < 0) return false;

	std::map<int, std::size_t>::iterator it = impl->fdToIndex.find(fd);
	if (it == impl->fdToIndex.end()) return false;

	impl->fds[it->second].events = toPollEvents(events);

	return true;
}

bool Poller::remove(int fd) {
	if (fd < 0) return false;

	std::map<int, std::size_t>::iterator it = impl->fdToIndex.find(fd);
	if (it == impl->fdToIndex.end()) return false;

	if (it->second != impl->fds.size() - 1) {
		struct pollfd last = impl->fds.back();

		impl->fds[it->second]	 = last;
		impl->fdToIndex[last.fd] = it->second;
	}

	impl->fds.pop_back();
	impl->fdToIndex.erase(it);

	return true;
}

int Poller::wait(std::vector<Event> &outEvents, int timeoutMs) {
	outEvents.clear();

	int eventCnt = poll(
			impl->fds.empty() ? NULL : &impl->fds.front(),
			impl->fds.size(),
			timeoutMs
	);

	if (eventCnt < 0) return (errno == EINTR ? 0 : -1);
	else if (eventCnt == 0) return 0;

	try {
		outEvents.reserve(eventCnt);
	} catch (...) {
		return -1;
	}
	for (std::vector<struct pollfd>::iterator it = impl->fds.begin();
			it != impl->fds.end() && eventCnt > 0;
			++it) {
		if (it->revents) {
			outEvents.push_back(Event(it->fd, fromPollEvents(it->revents)));
			eventCnt--;
		}
	}

	return static_cast<int>(outEvents.size());
}

} // namespace net
