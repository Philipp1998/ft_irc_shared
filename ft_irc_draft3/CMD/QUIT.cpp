#include "../INC/Server.hpp"

void Server::QUIT(int fd)
{
	RmChannels(fd);
	RemoveClient(fd);
	RemoveFds(fd);
	close(fd);
}