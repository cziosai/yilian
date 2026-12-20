#ifndef CLIENT_H
#define CLIENT_H
#include "Config.h"
#include "Socket.h"
#include "LoopJob.h"
#include "ICMPHeader.h"
#include "Proxy.h"
#include "TcpProxy.h"
#include "UdpProxy.h"

int AppClientNum = 0;

class Client: public LoopJob
{
public:
    // 控制包代码
    static const unsigned char CTRL = 203;
    static const unsigned short AUTHENTICATED = 200; //验证成功 
    static const unsigned short CLOSE_BY_SERVER = 400; //服务器主动关闭 
    static const unsigned short RECV_BAD_PACKET = 401; //收到坏包 
    static const unsigned short BAD_NAME_OR_PASSWD = 403; //错误用户名或密码 
    static const unsigned short SERVER_CLIENT_MAX = 404; //服务器客户端达到最大 
    long clientId;

    Client(Socket *socket)
    {
        UID++;
        clientId = UID;
        closed = false;
        authenticated = false;
        clientSocket = socket;
        cacheBytes = new char[Config::MTU * 2];
        cacheBytesSize = 0;
        buffer = new char[Config::MTU];
    }

    ~Client()
    {
        if(!closed)
        {
            close();
        }
        delete cacheBytes;
        delete buffer;
        delete clientSocket;
    }

    void close(int code = 0)
    {
        if(code != 0)
        {
            char msg[IPHeader::IP4_HEADER_SIZE] = {0};
            IPHeader ipheader = IPHeader(msg, 0);
            ipheader.setHeaderLength(IPHeader::IP4_HEADER_SIZE);
            int totalLength = IPHeader::IP4_HEADER_SIZE;
            ipheader.setTotalLength(totalLength);
            ipheader.setProtocol(Client::CTRL);
            ipheader.setFlagsAndOffset(Config::CLIENT_MAX_PROXY);
            ipheader.setTos(100);
            ipheader.setIdentification(code);
            sendToClient(msg, totalLength);
        }
        quit();
        closed = true;
        clientSocket->iClose();
        closeAllProxy();
        printf("[Client]client(%ld) closed.\n", clientId);
    }

    bool isClose()
    {
        return closed;
    }

    void sendToClient(char *bytes, int size)
    {
        int res = clientSocket->dataSend(bytes, size);
        if(res == 0 || (res > 0 && res < size))
        {
            printf("[Client]client(%ld) send packet to client error, res=%d.\n", clientId, res);
            close();
        }
    }

    /*
    * 接收数据包 建立新代理
    */
    void onTCPUDPPacketReceived(char *packet, int size, unsigned char protocol)
    {
        // 清除已关闭代理，防止数据发送给已关闭代理
        clearClosedProxy();
        // 清除长时间未活动代理，减小内存使用，可能会导致网络问题
        if (proxys.size() > Config::CLIENT_MAX_PROXY)
        {
            int clearNum =  clearExpireProxy();
            if(clearNum > 0) printf("[Client]client(%ld) proxy number max, cleaned up number %d, now proxy number %lu.\n", clientId, clearNum, proxys.size());
        }

        // 检查该代理是否创建
        for (int i = 0; i < proxys.size(); i++)
        {
            Proxy *proxy = proxys[i];
            if (proxy->equal(packet))
            {
                proxy->processPacket(packet, size);
                return;
            }
        }

        // 代理没创建，建立新代理
        if(protocol == IPHeader::TCP)
        {
            Proxy *proxy = new TcpProxy(clientId, clientSocket, packet);
            proxy->processFirstPacket(packet, size);
            proxys.push_back(proxy);
        }
        else if(protocol == IPHeader::UDP)
        {
            Proxy *proxy = new UdpProxy(clientId, clientSocket, packet);
            proxy->processFirstPacket(packet, size);
            proxys.push_back(proxy);
        }
    }

    /*
     * 清除不活动代理
     */
    int clearExpireProxy()
    {
        int ret = 0;
        for (int i = 0; i < proxys.size(); i++)
        {
            Proxy *proxy = proxys[i];
            if(proxy->isExpire())
            {
                if(!proxy->isClose())
                {
                    proxy->close();
                }
                proxys.erase(proxys.begin() + i);
                i--;
                ret++;
                delete proxy;
            }
        }
        return ret;
    }

    /*
     * 清除已关闭代理
     */
    int clearClosedProxy()
    {
        int ret = 0;
        for (int i = 0; i < proxys.size(); i++)
        {
            Proxy *proxy = proxys[i];
            if(proxy->isClose())
            {
                proxys.erase(proxys.begin() + i);
                i--;
                ret++;
                delete proxy;
            }
        }
        return ret;
    }

    /*
     * 清除所有代理
     */
    int closeAllProxy()
    {
        int ret = 0;
        for (int i = 0; i < proxys.size(); i++)
        {
            Proxy *proxy = proxys[0];
            if(!proxy->isClose())
            {
                proxy->close();
            }
            proxys.erase(proxys.begin());
            i--;
            ret++;
            delete proxy;
        }
        return ret;
    }

    /*
     * 获取TCP代理数量
     */
    int getTcpProxyNum()
    {
        int ret = 0;
        for (int i = 0; i < proxys.size(); i++)
        {
            Proxy *proxy = proxys[i];
            if(proxy->getProtocol() == IPHeader::TCP)
            {
                ret++;
            }
        }
        return ret;
    }

    /*
     * 获取UDP代理数量
     */
    int getUdpProxyNum()
    {
        int ret = 0;
        for (int i = 0; i < proxys.size(); i++)
        {
            Proxy *proxy = proxys[i];
            if(proxy->getProtocol() == IPHeader::UDP)
            {
                ret++;
            }
        }
        return ret;
    }

    /*
     * 获取上传流量
     */
    int getUpDataBytes()
    {
        return clientSocket->upDataBytes;
    }

    /*
     * 获取下载流量
     */
    int getDownDataBytes()
    {
        return clientSocket->downDataBytes;
    }

    /*
     * 处理ICMP包
     */
    void onIPCMPacketReceived(char *bytes, int size)
    {
        IPHeader ipHeader = IPHeader(bytes, 0);
        ICMPHeader icmpHeader = ICMPHeader(bytes, IPHeader::IP4_HEADER_SIZE);
        int srcIp = ipHeader.getSourceIP();
        int destIp = ipHeader.getDestinationIP();
        ipHeader.setSourceIP(destIp);
        ipHeader.setDestinationIP(srcIp);

        bool canReply = true;
        if(icmpHeader.getType() ==  8 && icmpHeader.getCode() == 0)
        {
            icmpHeader.setType((char) 0);
            icmpHeader.setCode((char) 0);
        }
        else if(icmpHeader.getType() == 13 && icmpHeader.getCode() == 0)
        {
            icmpHeader.setType((char) 14);
            icmpHeader.setCode((char) 0);
        }
        else if(icmpHeader.getType() == 17 && icmpHeader.getCode() == 0)
        {
            icmpHeader.setType((char) 18);
            icmpHeader.setCode((char) 0);
        }
        else
        {
            canReply = false;
        }
        if(canReply)
        {
            icmpHeader.ComputeICMPChecksum(ipHeader);
            sendToClient(bytes, size);
        }
    }

    /*
     * 处理控制包
     */
    int onCTRLPacketReceived(char *packet, int size)
    {
        int res = 0;
        IPHeader revHeader = IPHeader(packet, 0);
        int state =  revHeader.getTos();
        int totalLength = IPHeader::IP4_HEADER_SIZE + 8;
        char msg[totalLength] = {0};
        IPHeader ipheader = IPHeader(msg, 0);
        ipheader.setHeaderLength(IPHeader::IP4_HEADER_SIZE);
        ipheader.setTotalLength(totalLength);
        ipheader.setProtocol(Client::CTRL);
        ipheader.setFlagsAndOffset(Config::CLIENT_MAX_PROXY);
        ipheader.setTos(state);

        if(state == 100)//状态控制包
        {
            // header.getSourceIP() 为用户名
            // header.getDestinationIP() 为密码
            if (revHeader.getSourceIP() == Config::USER_NAME && revHeader.getDestinationIP() == Config::USER_PASSWD)
            {
                authenticated = true;
                printf("[Client]client(%ld) user %u verify success, establish connection.\n", clientId, revHeader.getSourceIP());
                ipheader.setIdentification(AUTHENTICATED);
            }
            else
            {
                printf("[Client]client(%ld) establish connection verify user name and password fail, closeing.\n", clientId);
                ipheader.setIdentification(BAD_NAME_OR_PASSWD);
                sendToClient(msg, totalLength);
                close();
                return -4;
            }
        }
        else if(state == 101)//查询服务器状态
        {
            ipheader.setSourceIP(getTcpProxyNum());
            ipheader.setDestinationIP(getUdpProxyNum());
            ipheader.setCrc(AppClientNum);
            CommonMethods::writeInt(msg, IPHeader::IP4_HEADER_SIZE, getUpDataBytes());
            CommonMethods::writeInt(msg, IPHeader::IP4_HEADER_SIZE + 4, getDownDataBytes());
        }
        sendToClient(msg, totalLength);
        return res;
    }


    /*
     * 处理IP数据包 TCP包让tcpProxy处理 UDP包让udpProxy处理 其他包不处理 并关闭客户端
     */
    int processIPPacket(char *packet, int size)
    {
        IPHeader header = IPHeader(packet, 0);
        unsigned char protocol = header.getProtocol();

        if(!authenticated)
        {

            if(protocol == Client::CTRL)
            {
                onCTRLPacketReceived(packet, size);
            }
            else
            {
                printf("[Client]client(%ld) login fail, closeing.\n", clientId);
                close(RECV_BAD_PACKET); //RECV_BAD_PACKET 收到错误包
                return -2; //第一个包格式错误
            }
        }
        else
        {
            if (protocol == IPHeader::TCP)
            {
                onTCPUDPPacketReceived(packet, size, IPHeader::TCP);
            }
            else if(protocol == IPHeader::UDP)
            {
                onTCPUDPPacketReceived(packet, size, IPHeader::UDP);
            }
            else if(protocol == IPHeader::ICMP)
            {
                onIPCMPacketReceived(packet, size);
            }
            else if(protocol == Client::CTRL)
            {
                return onCTRLPacketReceived(packet, size);
            }
            else
            {
                printf("[Client]client(%ld) recvive unknown protocol packet, closeing.\n", clientId);
                printf("[Client]client(%ld) ip info%s.\n", clientId ,header.toString().c_str());
                close(RECV_BAD_PACKET); //收到错误包
                return -3; //无法处理的IP协议
            }
        }
        return 0;
    }

    /*
     * 对接收的数据分包
     */
    int processRecvBytes(char *bytes, int size)
    {
        int ret = 0;
        if (cacheBytesSize > 0)
        {
            memcpy(cacheBytes + cacheBytesSize, bytes, size);
            size = cacheBytesSize + size;
            cacheBytesSize = 0;
            ret = processRecvBytes(cacheBytes, size);
            return ret;
        }

        if (size < IPHeader::IP4_HEADER_SIZE)
        {
            memcpy(cacheBytes, bytes, size);
            cacheBytesSize = size;
            return 0;
        }

        IPHeader IpHeader = IPHeader(bytes, 0);
        int totalLength = IpHeader.getTotalLength();
        if(totalLength <= 0 || totalLength > Config::MTU)
        {
            printf("[Client]client(%ld) recvive bad length packet, closeing\n", clientId);
            close(RECV_BAD_PACKET); //收到错误包
            return -1; //长度非法
        }

        if (totalLength < size)
        {
            ret = processIPPacket(bytes, totalLength);
            if(ret != 0)
            {
                return ret;
            }
            int nextDataSize = size - totalLength;
            ret = processRecvBytes(bytes + totalLength, nextDataSize);
        }
        else if (totalLength == size)
        {
            ret = processIPPacket(bytes, size);
        }
        else
        {
            memcpy(cacheBytes, bytes, size);
            cacheBytesSize = size;
        }
        return ret;
    }


    bool loop()
    {
    	this->jobState = 0;
        int size = clientSocket->dataRecv(buffer, Config::MTU);
        if (size > 0)
        {
            processRecvBytes(buffer, size);
            if(size == Config::MTU)
            {
                this->jobState = 1;
            }
        }
        else if(size == 0)
        {
            printf("[Client]client(%ld) socket remote closed, closeing.\n", clientId);
            close();
            return true;
        }
        else
        {
            this->sleepCount = Config::LOOP_SLEEP_COUNT;
        }
        return false;
    }

    /*
     * 过期判断
     */
    bool isExpire()
    {
        time_t now = std::time(NULL);
        return (now - clientSocket->lastRecvRefreshTime) > Config::CLIENT_EXPIRE_TIME || (now - clientSocket->lastSendRefreshTime) > Config::CLIENT_EXPIRE_TIME;
    }

private:
    // 客户端套接字
    Socket *clientSocket;
    // 缓存数据
    char *cacheBytes;
    // 缓存数据大小
    int cacheBytesSize;
    // 已关闭状态
    bool closed;
    //已登录
    bool authenticated;
    // 接收缓存
    char *buffer;
    // 代理连接容器
    std::vector<Proxy *> proxys;
    // 客户端ID生成
    static long UID;
};

long Client::UID = 0;

#endif

