#include "net/Poller.hpp"
#include <cerrno>
#include <cstddef>
#include <cstring>
#include <new>
#include <stdexcept>
#include <sys/epoll.h>
#include <unistd.h>
#include <vector>

namespace {

const std::size_t INIT_EVENTS = 64;
const std::size_t MAX_EVENTS  = 4096;

unsigned int smearMask(unsigned int mask) {
	return 0u - (mask != 0u);
}

unsigned int toEpollEvents(unsigned int events) {
	unsigned int epollEvent = 0u;
	epollEvent |= EPOLLIN & smearMask(events & net::EV_READ);
	epollEvent |= EPOLLOUT & smearMask(events & net::EV_WRITE);
	return epollEvent;
}

unsigned int fromEpollEvents(unsigned int epollEvents) {
	unsigned int events = 0u;
	events |= net::EV_READ & smearMask(epollEvents & EPOLLIN);
	events |= net::EV_WRITE & smearMask(epollEvents & EPOLLOUT);
	events |= net::EV_ERROR & smearMask(epollEvents & EPOLLERR);
	events |= net::EV_HANGUP & smearMask(epollEvents & EPOLLHUP);
	return events;
}

struct epoll_event makeEpollEvent(int fd, unsigned int events) {
	struct epoll_event epollEvent;

	std::memset(&epollEvent, 0, sizeof(epoll_event));

	epollEvent.data.fd = fd;
	epollEvent.events  = toEpollEvents(events);

	return epollEvent;
}

} // namespace

namespace net {

struct Poller::Impl {
	int								epollfd;
	std::vector<struct epoll_event> epollEvents;
};

Poller::Poller() : impl(new Impl()) {
	impl->epollfd = epoll_create(1);

	if (impl->epollfd == -1) {
		delete impl;
		throw std::runtime_error("epoll_create failed");
	}

	try {
		impl->epollEvents.resize(INIT_EVENTS);
	} catch (...) {
		(void)::close(impl->epollfd);
		delete impl;
		throw;
	}
}

Poller::~Poller() {
	(void)::close(impl->epollfd);
	delete impl;
}

bool Poller::add(int fd, unsigned int events) {
	if (fd < 0) return false;

	struct epoll_event ev = makeEpollEvent(fd, events);

	if (epoll_ctl(impl->epollfd, EPOLL_CTL_ADD, fd, &ev) == -1) {
		return false;
	}

	return true;
}

bool Poller::modify(int fd, unsigned int events) {
	if (fd < 0) return false;

	struct epoll_event ev = makeEpollEvent(fd, events);

	if (epoll_ctl(impl->epollfd, EPOLL_CTL_MOD, fd, &ev) == -1) {
		return false;
	}

	return true;
}

bool Poller::remove(int fd) {
	if (fd < 0) return false;

	struct epoll_event ev;
	std::memset(&ev, 0, sizeof(epoll_event));

	if (epoll_ctl(impl->epollfd, EPOLL_CTL_DEL, fd, &ev) == -1) {
		return false;
	}

	return true;
}

int Poller::wait(std::vector<Event> &outEvents, int timeoutMs) {
	outEvents.clear();

	int eventCnt = epoll_wait(
			impl->epollfd,
			&impl->epollEvents[0],
			static_cast<int>(impl->epollEvents.size()),
			timeoutMs
	);

	if (eventCnt < 0) return (errno == EINTR ? 0 : -1);
	if (eventCnt == 0) return 0;

	try {
		outEvents.reserve(eventCnt);
	} catch (...) {
		return -1;
	}

	for (int i = 0; i < eventCnt; i++) {
		struct epoll_event ev = impl->epollEvents[i];
		outEvents.push_back(Event(ev.data.fd, fromEpollEvents(ev.events)));
	}

	if (static_cast<std::size_t>(eventCnt) == impl->epollEvents.size() &&
			impl->epollEvents.size() < MAX_EVENTS) {
		try {
			impl->epollEvents.resize(
					std::min(impl->epollEvents.size() * 2, MAX_EVENTS)
			);
		} catch (...) {
		}
	}

	return eventCnt;
}

} // namespace net
