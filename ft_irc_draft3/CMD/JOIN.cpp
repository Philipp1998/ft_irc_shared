#include "../INC/Server.hpp"

int Server::SearchForClients(std::string nickname)
{
	int count = 0;
	for (size_t i = 0; i < this->channels.size(); i++)
	{
		if (this->channels[i].GetClientInChannel(nickname))
			count++;
	}
	return count;
}

bool IsInvited(Client *cli, std::string channelName, int flag)
{
	if(cli->GetInviteChannel(channelName))
	{
		if (flag == 1)
			cli->RmChannelInvite(channelName);
		return true;
	}
	return false;
}

void Server::ExistCh(std::string channelName, std::string key, Channel *cha, int fd)
{
	Client *cli = GetClient(fd);
	if (cha->GetClientInChannel(cli->GetNickName()))
		return;
	if (SearchForClients(cli->GetNickName()) >= 10)
	{
		_sendResponse(ERR_TOOMANYCHANNELS(cli->GetNickName(), "#" + channelName), fd);
		return;
	}
	if (cha->GetLimit() && cha->GetClientsNumber() >= cha->GetLimit())
	{
		_sendResponse(ERR_CHANNELISFULL(cli->GetNickName(), "#" + channelName), fd);
		return;
	}
	if (!cha->GetPassword().empty() && cha->GetPassword() != key)
	{
		if (!IsInvited(cli, channelName, 0))
		{
			_sendResponse(ERR_BADCHANNELKEY(cli->GetNickName(), "#" + channelName), fd);
			return;
		}
	}
	if (cha->GetInvitOnly())
	{
		if (!IsInvited(cli, channelName, 1))
		{
			_sendResponse(ERR_INVITEONLYCHAN(cli->GetNickName(), "#" + channelName), fd);
			return;
		}
	}
	cha->add_client(*cli);
	if(cha->GetTopicName().empty())
		_sendResponse(RPL_JOINMSG(cli->getHostname(), cli->getIpAdd(), channelName) + \
			RPL_NAMREPLY(cli->GetNickName(), cha->GetName(), cha->clientChannel_list()) + \
			RPL_ENDOFNAMES(cli->GetNickName(), cha->GetName()), fd);
	else
		_sendResponse(RPL_JOINMSG(cli->getHostname(), cli->getIpAdd(), channelName) + \
			RPL_TOPICIS(cli->GetNickName(), cha->GetName(), cha->GetTopicName()) + \
			RPL_NAMREPLY(cli->GetNickName(), cha->GetName(), cha->clientChannel_list()) + \
			RPL_ENDOFNAMES(cli->GetNickName(), cha->GetName()), fd);
    cha->sendTo_all(RPL_JOINMSG(cli->getHostname(), cli->getIpAdd(), channelName), fd);
}

void Server::NotExistCh(std::string channelName, int fd)
{
	Client *cli = GetClient(fd);
	if (SearchForClients(cli->GetNickName()) >= 10)
	{
		_sendResponse(ERR_TOOMANYCHANNELS(cli->GetNickName(), "#" + channelName), fd);
		return;
	}
	Channel newChannel;
	newChannel.SetName(channelName);
	newChannel.add_admin(*cli);
	newChannel.set_creationtime();
	this->channels.push_back(newChannel);
    _sendResponse(RPL_JOINMSG(cli->getHostname(), cli->getIpAdd(), newChannel.GetName()) + \
        RPL_NAMREPLY(cli->GetNickName(), newChannel.GetName(), newChannel.clientChannel_list()) + \
        RPL_ENDOFNAMES(cli->GetNickName(), newChannel.GetName()), fd);
}

std::vector<std::string>	Server::splitArg(const std::string &s, char delimiter)
{
    std::vector<std::string> tokens;
    std::string token;
    std::istringstream iss(s);
    while (std::getline(iss, token, delimiter))
    {
        if (!token.empty())
            tokens.push_back(token);
    }
    return tokens;
}

void	Server::handle_Join(int fd, std::vector<std::string> params)
{
	std::vector<std::string> channelNames = splitArg(params[1], ',');
    std::vector<std::string> keys;
    if (params.size() >= 3)
		keys = splitArg(params[2], ',');
	for (size_t i = 0; i < channelNames.size(); ++i)
    {
        std::string channelName = channelNames[i];
        std::string key = "";
        if (i < keys.size())
            key = keys[i];
        if (channelName.empty() || (channelName[0] != '#' && channelName[0] != '&'))
        {
			_sendResponse(ERR_NOSUCHCHANNEL(GetClient(fd)->GetNickName(), channelName), fd);
            continue;
        }
		channelName.erase(channelName.begin());
		Channel *cha = GetChannel(channelName);
		if (!cha)
			NotExistCh(channelName, fd);
		else
			ExistCh(channelName, key, cha, fd);
	}
}