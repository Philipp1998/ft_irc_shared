#include "../INC/Server.hpp"

bool Server::isValidNickname(std::string& nickname)
{
		
	if (!nickname.empty() && (nickname[0] == '&' || nickname[0] == '#' || nickname[0] == ':'))
		return false;
	for (size_t i = 1; i < nickname.size(); i++)
	{
		if(!std::isalnum(nickname[i]) && nickname[i] != '_')
			return false;
	}
	return true;
}


bool Server::NicknameInUse(std::string& nickname)
{
	for (size_t i = 0; i < this->clients.size(); i++)
	{
		if (this->clients[i].GetNickName() == nickname)
			return true;
	}
	return false;
}

void	Server::handle_Nick(int fd, std::vector<std::string> params)
{
	Client *cli = GetClient(fd);
	std::string newNickname = params[1];
	if (!isValidNickname(newNickname))
	{
		_sendResponse(ERR_ERRONEUSNICK(std::string(newNickname)), fd);
		return ;
	}
	if (NicknameInUse(newNickname) && cli && cli->GetNickName() != newNickname)
	{
		if (cli->GetNickName().empty())
		{
			std::string	tmp_name = "*";
			cli->SetNickname(tmp_name);
		}
	    _sendResponse(ERR_NICKNAMEINUSE(std::string(newNickname)), fd); 
		return ;
	}
	if (cli && cli->getRegistered())
	{
		std::string oldnick = cli->GetNickName();
		cli->SetNickname(newNickname);
		for (size_t i = 0; i < channels.size(); i++)
		{
			Client *cl = channels[i].GetClientInChannel(oldnick);
			if (cl)
				cl->SetNickname(newNickname);
		}
		if (!oldnick.empty() && oldnick != newNickname)
		{
			if (oldnick == "*" && !cli->GetUserName().empty())
			{
				cli->setLoggedin(true);
				_sendResponse(RPL_CONNECTED(cli->GetNickName()), fd);
				_sendResponse(RPL_NICKCHANGE(cli->GetNickName(), newNickname), fd);
			}
			else
				_sendResponse(RPL_NICKCHANGE(oldnick, newNickname), fd);
			return ;
		}
		
	}
	else if (cli && !cli->getRegistered())
	{
		_sendResponse(ERR_NOTREGISTERED(newNickname), fd);
		return ;
	}
	if (cli && cli->getRegistered() && !cli->GetUserName().empty() && !cli->GetNickName().empty() && cli->GetNickName() != "*" && !cli->GetLoggedIn())
	{
		cli->setLoggedin(true);
		_sendResponse(RPL_CONNECTED(cli->GetNickName()), fd);
	}
}
