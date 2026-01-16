#include "../INC/Server.hpp"

void	Server::handle_User(int fd, std::vector<std::string> params)
{
	Client *cli = GetClient(fd); 
	if (cli && params.size() < 5)
	{
		_sendResponse(ERR_NEEDMOREPARAMS(params[0]), fd);
		return ;
	}
	if (!cli  || !cli->getRegistered())
	{
		_sendResponse(ERR_NOTREGISTERED(std::string("*")), fd);
		return ;
	}
	else if (cli && !cli->GetUserName().empty())
	{
		_sendResponse(ERR_ALREADYREGISTERED(cli->GetNickName()), fd);
		return ;
	}
	else
		cli->SetUsername(params[1]);
	if (cli && cli->getRegistered() && !cli->GetUserName().empty() && !cli->GetNickName().empty() && cli->GetNickName() != "*"  && !cli->GetLoggedIn())
	{
		cli->setLoggedin(true);
		_sendResponse(RPL_CONNECTED(cli->GetNickName()), fd);
	}
}
