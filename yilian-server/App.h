#ifndef APP_H
#define APP_H
#include <vector>
#include "Config.h"
#include "Socket.h"
#include "ServerSocket.h"
#include "Client.h"

class App: public LoopJob
{
public:
	App()
	{
		closed = false;
		unsigned char ip[] = {0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00};
		serverSocket = ServerSocket(ip, Config::PORT);
		if(!serverSocket.isClose())
		{
			printf("[App]App mtu=%d.\n", Config::MTU);
			printf("[App]socket bind 0.0.0.0.0.0.0.0:%d success.\n", Config::PORT);
			printf("[App]authenticate user name %d password %d verify.\n", Config::USER_NAME, Config::USER_PASSWD);
		}
		else
		{
			perror("[App]socket error msg");
			printf("[App]socket bind 0.0.0.0.0.0.0.0:%d fail.\n", Config::PORT);
			close();
		}
	}

	~App()
	{
		if(!closed)
		{
			close();
		}
	}

	void close()
	{
		quit();
		closed = true;
		serverSocket.iClose();
		closeAllClient();
		printf("[App]App closed.\n");
	}

	bool isClose()
	{
		return closed;
	}
	
	/*
	 * 清除不活动客户端 
	 */
	int clearExpireClient()
	{
		int ret = 0;
		for (int i = 0; i < clients.size(); i++)
		{
			Client *client = clients[i];
			if(client->isExpire())
			{
				if(!client->isClose())
				{
					client->close(Client::CLOSE_BY_SERVER);
				}
				clients.erase(clients.begin() + i);
				i--;
				ret++;
				delete client;
			}
		}	
		return ret;
	}

	/*
	 * 清除已关闭客户端 
	 */
	int clearClosedClient()
	{
		int ret = 0;
		for (int i = 0; i < clients.size(); i++)
		{
			Client *client = clients[i];
			if(client->isClose())
			{
				clients.erase(clients.begin() + i);
				i--;
				ret++;
				delete client;
			}

		}
		return ret;
	}
	
	/*
	 * 清除所有客户端 
	 */
	int closeAllClient()
	{
		int ret = 0;
		for (int i = 0; i < clients.size(); i++)
		{
			Client *client = clients[i];
			if(!client->isClose())
			{
				client->close(Client::CLOSE_BY_SERVER);
			}
			clients.erase(clients.begin());
			i--;
			ret++;
			delete client;
		}
		return ret;
	}
	

	bool loop()
	{
		//清除过期代理 
		clearExpireClient();
		//清楚已关闭代理 
		clearClosedClient();
		int socket_fd = serverSocket.getClientSocket();
		//没有客户端连接 
		if(socket_fd == -1)
		{
			this->sleepCount = Config::LOOP_SLEEP_COUNT;
			return false;
		}
		//套接字已关闭 
		if(socket_fd == 0)
		{
			close();
			perror("[App]socket error msg");
			printf("[App]app server socket error closed.\n");
			return true;
		}

		Socket *socket = new Socket(socket_fd);
		Client *client = new Client(socket);
		// 是否建立客户端
		if (clients.size() < Config::MAX_CLIENT_NUM)
		{
			clients.push_back(client);
			AppClientNum = clients.size();
			printf("[App]new client(%ld)connecting, total client number %lu.\n", client->clientId, clients.size());
		}
		else
		{
			printf("[App]client connet number reach max, total: %lu, client closeing.\n", clients.size());
			client->close(Client::SERVER_CLIENT_MAX);
			delete client;
		}
		return false;
	}

private:
	// 服务器套接字
	ServerSocket serverSocket;
	// 客户端容器
	std::vector<Client*> clients;
	// 已关闭状态
	bool closed;
};

#endif

