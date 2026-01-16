#include "../INC/Server.hpp"

void	Server::handle_Part(int fd, std::vector<std::string> params)
{
	Client *cli = GetClient(fd);
	std::vector<std::string> channelNames = splitArg(params[1], ',');
	for (size_t i = 0; i < channelNames.size(); ++i)
    {
        std::string channelName = channelNames[i];
		if (channelName.empty() || (channelName[0] != '#' && channelName[0] != '&'))
        {
			_sendResponse(ERR_NOSUCHCHANNEL(cli->GetNickName(), channelName), fd);
            continue;
        }
		channelName.erase(channelName.begin());
		Channel *cha = GetChannel(channelName);
		if (!cha)
			_sendResponse(ERR_NOSUCHCHANNEL(cli->GetNickName(), "#" + channelName), fd);
		else
		{
			if (!cha->get_client(fd) && !cha->get_admin(fd))
			{
				_sendResponse(ERR_NOTONCHANNEL(cli->GetNickName(), "#" + channelName), fd);
				continue;
			}
			std::string message = ":" + cli->GetNickName() + "!~" + cli->GetUserName() + "@localhost PART #" + channelName + "\r\n";
			cha->sendTo_all(message);
			if (cha->get_admin(cha->GetClientInChannel(cli->GetNickName())->GetFd()))
				cha->remove_admin(cha->GetClientInChannel(cli->GetNickName())->GetFd());
			else
				cha->remove_client(cha->GetClientInChannel(cli->GetNickName())->GetFd());
			if (cha->GetClientsNumber() == 0)
				RemoveChannel(channelName);
		}
	}
}