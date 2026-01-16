#ifndef SERVER_HPP
#define SERVER_HPP

#include <iostream>
#include <vector>
#include <sstream>
#include <sys/socket.h>
#include <sys/types.h>
#include <netinet/in.h>
#include <fcntl.h>
#include <unistd.h>
#include <arpa/inet.h>
#include <netdb.h>
#include <poll.h>
#include <csignal>
#include <cstring>
#include <cstdlib>
#include <fstream>
#include <ctime>
#include "Client.hpp"
#include "Channel.hpp"
#include "replies.hpp"


#define RED "\e[1;31m"
#define WHI "\e[0;37m"
#define GRE "\e[1;32m"
#define YEL "\e[1;33m"

class Client;
class Channel;

class Server
{
private:
	int port;
	int server_fdsocket;
	static bool Signal;
	std::string password;
	std::vector<Client> clients;
	std::vector<Channel> channels;
	std::vector<struct pollfd> pollFds;
public:
	Server();
	~Server();
	Server(Server const &src);
	Server &operator=(Server const &src);
	//---------------//Getters
	int GetFd();
	int GetPort();
	std::string GetPassword();
	Client *GetClient(int fd);
	Client *GetClientNick(std::string nickname);
	Channel *GetChannel(std::string name);
	//---------------//Setters
	void SetFd(int server_fdsocket);
	void SetPort(int port);
	void SetPassword(std::string password);
	void AddClient(Client newClient);
	void AddChannel(Channel newChannel);
	void AddFds(pollfd newFd);
	//---------------//Remove Methods
	void RemoveClient(int fd);
	void RemoveChannel(std::string name);
	void RemoveFds(int fd);
	void RmChannels(int fd);
	//---------------//Send Methods
	void	_sendResponse(std::string response, int fd);
	//---------------//Close and Signal Methods
	static void SignalHandler(int signum);
	void close_fds();
	//---------------//Server Methods
	void run(int port, std::string pass);
	void acceptNewClient();
	void setupSocket();
	void handleClientRead(int fd);
	//---------------//Parsing Methods
	std::vector<std::string> split_cmd(std::string &str);
	void parse_exec_cmd(std::string &cmd, int fd);
	//---------------//Authentication Methods
	bool is_registered(int fd);
	bool NicknameInUse(std::string& nickname);
	bool isValidNickname(std::string& nickname);
	void handle_Pass(int fd, std::vector<std::string> params);
	void handle_User(int fd, std::vector<std::string> params);
	void handle_Nick(int fd, std::vector<std::string> params);
	//---------------------------//QUIT CMD
	void	QUIT(int fd);
	//---------------------------//JOIN CMD
	int		SearchForClients(std::string nickname);
	void	ExistCh(std::string channelName, std::string key, Channel *cha, int fd);
	void	NotExistCh(std::string channelName, int fd);
	void	handle_Join(int fd, std::vector<std::string> params);
	std::vector<std::string> splitArg(const std::string &s, char delimiter);
	//---------------------------//PART CMD
	void	handle_Part(int fd, std::vector<std::string> params);
	//---------------------------//KICK CMD

	//---------------------------//PRIVMSG CMD

	//---------------------------//MODE CMD

	//---------------------------//TOPIC CMD

	//---------------------------//INVITE CMD

};

#endif