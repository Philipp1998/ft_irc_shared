#include "../INC/Server.hpp"

Server::Server(){this->server_fdsocket = -1;}
Server::~Server(){}
Server::Server(Server const &src){*this = src;}
Server &Server::operator=(Server const &src)
{
	if (this != &src)
	{
		this->port = src.port;
		this->server_fdsocket = src.server_fdsocket;
		this->password = src.password;
		this->clients = src.clients;
		this->channels = src.channels;
		this->pollFds = src.pollFds;
	}
	return *this;
}

int Server::GetPort(){return this->port;}
int Server::GetFd(){return this->server_fdsocket;}
Client *Server::GetClient(int fd)
{
	for (size_t i = 0; i < this->clients.size(); i++)
	{
		if (this->clients[i].GetFd() == fd)
			return &this->clients[i];
	}
	return NULL;
}
Client *Server::GetClientNick(std::string nickname)
{
	for (size_t i = 0; i < this->clients.size(); i++)
	{
		if (this->clients[i].GetNickName() == nickname)
			return &this->clients[i];
	}
	return NULL;
}

Channel *Server::GetChannel(std::string name)
{
	for (size_t i = 0; i < this->channels.size(); i++)
	{
		if (this->channels[i].GetName() == name)
			return &channels[i];
	}
	return NULL;
}

void Server::SetFd(int fd){this->server_fdsocket = fd;}
void Server::SetPort(int port){this->port = port;}
void Server::SetPassword(std::string password){this->password = password;}
std::string Server::GetPassword(){return this->password;}
void Server::AddClient(Client newClient){this->clients.push_back(newClient);}
void Server::AddChannel(Channel newChannel){this->channels.push_back(newChannel);}
void Server::AddFds(pollfd newFd){this->pollFds.push_back(newFd);}

void Server::RemoveClient(int fd)
{
	for (size_t i = 0; i < this->clients.size(); i++)
	{
		if (this->clients[i].GetFd() == fd)
			{this->clients.erase(this->clients.begin() + i); return;}
	}
}
void Server::RemoveChannel(std::string name)
{
	for (size_t i = 0; i < this->channels.size(); i++)
	{
		if (this->channels[i].GetName() == name)
			{this->channels.erase(this->channels.begin() + i); return;}
	}
}
void Server::RemoveFds(int fd)
{
	for (size_t i = 0; i < this->pollFds.size(); i++)
	{
		if (this->pollFds[i].fd == fd)
		{
			this->pollFds.erase(this->pollFds.begin() + i);
			return;
		}
	}
}
void	Server::RmChannels(int fd)
{
	for (size_t i = 0; i < this->channels.size(); i++)
	{
		int flag = 0;
		if (channels[i].get_client(fd))
			{channels[i].remove_client(fd); flag = 1;}
		else if (channels[i].get_admin(fd))
			{channels[i].remove_admin(fd); flag = 1;}
		if (channels[i].GetClientsNumber() == 0)
			{channels.erase(channels.begin() + i); i--; continue;}
		if (flag){
			std::string rpl = ":" + GetClient(fd)->GetNickName() + "!~" + GetClient(fd)->GetUserName() + "@localhost QUIT Quit\r\n";
			channels[i].sendTo_all(rpl);
		}
	}
}

void Server::_sendResponse(std::string response, int fd)
{
	if(send(fd, response.c_str(), response.size(), 0) == -1)
		std::cerr << "Response send() failed" << std::endl;
}

bool Server::Signal = false;
void Server::SignalHandler(int signum)
{
	(void)signum;
	std::cout << std::endl << "Signal Received!" << std::endl;
	Server::Signal = true;
}

void	Server::close_fds(){
	for(size_t i = 0; i < clients.size(); i++)
	{
		std::cout << RED << "Client <" << clients[i].GetFd() << "> Disconnected" << WHI << std::endl;
		close(clients[i].GetFd());
	}
	if (server_fdsocket != -1)
	{	
		std::cout << RED << "Server <" << server_fdsocket << "> Disconnected" << WHI << std::endl;
		close(server_fdsocket);
	}
}

void Server::setupSocket()
{
    sockaddr_in addr;
    server_fdsocket = socket(AF_INET, SOCK_STREAM, 0);
    if (server_fdsocket < 0)
        throw std::runtime_error("socket() failed");
    int enable = 1;
    setsockopt(server_fdsocket, SOL_SOCKET, SO_REUSEADDR, &enable, sizeof(enable));
    if (fcntl(server_fdsocket, F_SETFL, O_NONBLOCK) < 0)
		throw std::runtime_error("bind() failed");
    std::memset(&addr, 0, sizeof(addr));
    addr.sin_family = AF_INET;
    addr.sin_addr.s_addr = INADDR_ANY;
    addr.sin_port = htons(port);
    if (bind(server_fdsocket, (sockaddr *)&addr, sizeof(addr)) < 0)
        throw std::runtime_error("bind() failed");
    if (listen(server_fdsocket, SOMAXCONN) < 0)
        throw std::runtime_error("listen() failed");
    pollfd pfd;
    pfd.fd = server_fdsocket;
    pfd.events = POLLIN;
    pollFds.push_back(pfd);

    std::cout << "Server listening on port " << port << std::endl;
}

void Server::run(int port, std::string pass)
{
	this->password = pass;
	this->port = port;
	setupSocket();
    while (Server::Signal == false)
    {
        if (poll(&pollFds[0], pollFds.size(), -1) < 0)
		{
			if (errno == EINTR)
        		continue;
            throw std::runtime_error("poll() failed");
		}
        for (size_t i = 0; i < pollFds.size(); ++i)
        {
            if (!(pollFds[i].revents & POLLIN))
                continue;
            if (pollFds[i].fd == server_fdsocket)
                acceptNewClient();
            else
                handleClientRead(pollFds[i].fd);
        }
    }
	close_fds();
}

void Server::acceptNewClient()
{
    sockaddr_in clientAddr;
    socklen_t len = sizeof(clientAddr);

	memset(&clientAddr, 0, sizeof(clientAddr));
    int clientFd = accept(server_fdsocket, (sockaddr *)&clientAddr, &len);
    if (clientFd < 0)
	{
		std::cout << "accept() failed" << std::endl;
        return ;
	}
    if (fcntl(clientFd, F_SETFL, O_NONBLOCK) < 0)
	{
		std::cout << "fcntl() failed" << std::endl;
		return ;
	}
    pollfd pfd;
    pfd.fd = clientFd;
    pfd.events = POLLIN;
	pfd.revents = 0;
    pollFds.push_back(pfd);
	Client cli;
	cli.SetFd(clientFd);
	cli.setIpAdd(inet_ntoa((clientAddr.sin_addr)));
	clients.push_back(cli);

    std::cout << "New client connected (fd " << clientFd << ")" << std::endl;
}

void Server::handleClientRead(int fd)
{
	char buff[1024];
	memset(buff, 0, sizeof(buff));
	Client *cli = GetClient(fd);
	ssize_t bytes = recv(fd, buff, sizeof(buff) - 1 , 0);
	if(bytes <= 0)
	{
		std::cout << RED << "Client <" << fd << "> Disconnected" << WHI << std::endl;
		RmChannels(fd);
		RemoveClient(fd);
		RemoveFds(fd);
		close(fd);
	}
	else
	{ 
		cli->setBuffer(buff);
		if(cli->getBuffer().find_first_of("\r\n") == std::string::npos)
			return;
		std::string messageBuffer = cli->getBuffer();
		std::string::size_type pos;
		while ((pos = messageBuffer.find('\n')) != std::string::npos)
		{
			std::string message = messageBuffer.substr(0, pos);
			messageBuffer.erase(0, pos + 1);
			if (!message.empty() && message[message.size() - 1] == '\r')
				message.erase(message.size() - 1);
			parse_exec_cmd(message, fd);
		}
		if(GetClient(fd))
			GetClient(fd)->clearBuffer();
	}
}

std::vector<std::string> Server::split_cmd(std::string& cmd)
{
	std::vector<std::string> vec;
	std::istringstream iss(cmd);
	std::string token;
	while(iss >> token)
	{
		vec.push_back(token);
		token.clear();
	}
	return vec;
}

bool Server::is_registered(int fd)
{
	Client *cli = GetClient(fd);
	if (!cli || cli->GetNickName().empty() || cli->GetUserName().empty() || cli->GetNickName() == "*"  || !cli->GetLoggedIn())
		return false;
	return true;
}

void Server::parse_exec_cmd(std::string &cmd, int fd)
{
	if(cmd.empty())
		return ;
	std::vector<std::string> params = split_cmd(cmd);
	if (params.size() == 0)
		return ;
	if (params.size() < 2)
	{
		_sendResponse(ERR_NEEDMOREPARAMS(params[0]), fd);
		return ;
	}
	if(params[0] == "BONG" || params[0] == "bong")
		return ;
    if(params[0] == "PASS" || params[0] == "pass")
		handle_Pass(fd, params);
	else if (params[0] == "NICK" || params[0] == "nick")
		handle_Nick(fd, params);
	else if(params[0] == "USER" || params[0] == "user")
		handle_User(fd, params);
	else if (params[0] == "QUIT" || params[0] == "quit")
		QUIT(fd);
	else if(is_registered(fd))
	{
		if (params[0] == "JOIN" || params[0] == "join")
			handle_Join(fd, params);
		else if (params[0] == "PART" || params[0] == "part")
			handle_Part(fd, params);
		/*else if (params[0] == "KICK" || params[0] == "kick")
			handle_Kick(fd, params);
		else if (params[0] == "TOPIC" || params[0] == "topic")
			handle_Topic(fd, params);
		else if (params[0] == "MODE" || params[0] == "mode")
			handle_Mode(fd, params);
		else if (params[0] == "PRIVMSG" || params[0] == "privmsg")
			handle_Privmsg(fd, params);
		else if (params[0] == "INVITE" || params[0] == "invite")
			handle_Invite(fd, params);*/
		else
			_sendResponse(ERR_UNKNOWNCOMMAND(GetClient(fd)->GetNickName(), params[0]), fd);
	}
	else if (!is_registered(fd))
		_sendResponse(ERR_NOTREGISTERED(std::string("*")),fd);
}
