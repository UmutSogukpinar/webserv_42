#ifndef ASOCKET_CONTEXT_HPP
# define ASOCKET_CONTEXT_HPP

// ======= Built-in includes =======
# include <sys/types.h>
# include <stdint.h>
# include <ctime>
# include <set>
# include <vector>

// ===== forward declaration =====

namespace core { class ListenerRuntime;}

enum EpollMode
{
	EPOLL_MODE_LEVEL_TRIGGERED,
	EPOLL_MODE_ONE_SHOT
};

class ASocketContext
{
	protected:

		static int epfd_;
		static std::set<ASocketContext*> contexts_;

		core::ListenerRuntime *listener_;
		int fd_;
		bool isClosed_;
		std::time_t lastActivity_;
		uint32_t eventMask_;
		bool isInEpoll_;
		EpollMode epollMode_;
		bool isQueued_;
		bool queueRetryRequested_;

	public:
		// ======== Ctor & Dtor ========
		ASocketContext(
			int fd,
			core::ListenerRuntime* listener,
			EpollMode epollMode);
		virtual ~ASocketContext();

		// ======== Member functions ========
		virtual void handleEvent(uint32_t events) = 0;
		virtual void handleTimeout(std::time_t now);
		void updateEvents(uint32_t newEvents);
		void rearmEpoll();
		void markForDeletion();
		void touch();
		void setQueued(bool queued);
		void requestQueueRetry();
		bool consumeQueueRetry();

		//  ========== Setters & Getters ==========

		int getFd() const;
		void setFd(int fd);
		std::time_t getLastActivity() const;
		bool isQueued() const;

		static void setEpollFd(int epfd);
		static int getEpollFd();
		static bool isTracked(ASocketContext* ctx);
		static std::vector<ASocketContext*> collectTimedOut(std::time_t now);

		core::ListenerRuntime *getListener() const;

		bool isMarkedForDeletion() const;
};
#endif
