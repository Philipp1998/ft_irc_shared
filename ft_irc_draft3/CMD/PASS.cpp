#include "../INC/Server.hpp"

void Server::handle_Pass(int fd, std::vector<std::string> params)
{
	Client *cli = GetClient(fd);
	if (cli->getRegistered())
	{
		_sendResponse(ERR_ALREADYREGISTERED(cli->GetNickName()), fd);
		return;
	}
	std::string password = params[1];
	if (params[1] != password)
	{
		_sendResponse(ERR_PASSWDMISMATCH(std::string("*")), fd);
		return;
	}
	cli->setRegistered(true);
}
