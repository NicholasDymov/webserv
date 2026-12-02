#ifndef POLLER_HPP
#define POLLER_HPP

#include <vector>

namespace net {

enum EventType {
	EV_NONE	  = 0,
	EV_READ	  = 1,
	EV_WRITE  = 2,
	EV_ERROR  = 4,
	EV_HANGUP = 8
};

struct Event {
	int			 fd;
	unsigned int events;

	explicit Event(int fd = -1, unsigned int events = EV_NONE) :
			fd(fd),
			events(events) {}
};

class Poller {
  public:
	Poller();
	~Poller();

	bool add(int fd, unsigned int events);
	bool modify(int fd, unsigned int events);
	bool remove(int fd);
	int	 wait(std::vector<Event> &outEvents, int timeoutMs);

  private:
	Poller(const Poller &other);
	Poller &operator=(const Poller &other);

	struct Impl;
	Impl *impl;
};

} // namespace net

#endif
