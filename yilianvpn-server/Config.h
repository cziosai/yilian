#ifndef CONFIG_H
#define CONFIG_H

class Config
{
public:
	// 服务器监听端口
	static int PORT;
	// 数据包最大值
	static int MTU;
	// 用户名
	static int USER_NAME;
	// 用户密码
	static int USER_PASSWD;
	// 可连接客户端最大值
	static int MAX_CLIENT_NUM;
	// 单个客户端代理最大值
	static short CLIENT_MAX_PROXY;
	// 客户端过期时间秒
	static const long CLIENT_EXPIRE_TIME = 60 * 3;
	// TCP代理过期时间秒
	static const long TCP_PROXY_EXPIRE_TIME = 60 * 3;
	// UDP代理过期时间秒
	static const long UDP_PROXY_EXPIRE_TIME = 60 * 3;
	// TCP连接超时时间秒
	static const long TCP_CONNECT_TIMEOUT = 10;
	// Task 计时 
	static int LOOP_SLEEP_COUNT;
};

// 服务器监听端口
int Config::PORT = 4430;
// 数据包最大值
int Config::MTU = 1460;
// 用户名
int Config::USER_NAME = 1351606745;
// 用户密码
int Config::USER_PASSWD = 12345678;
// 可连接客户端最大值
int Config::MAX_CLIENT_NUM = 10;
// 单个客户端代理最大值
short Config::CLIENT_MAX_PROXY = 512;
// Task 睡眠倒计时 
int Config::LOOP_SLEEP_COUNT = 500;

#endif

