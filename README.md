# 易连vpn

# 如何运行服务器程序
## linux
1.上传程序源码到服务器

2.源码目录终端输入make编译程序
```  
 make
```  
3.运行程序
```  
 ./app port=4430
```
## windows
Dev-C++ IDE 编译运行

# 如何安装客户端

1.将build/yilianvpn-release.apk 拷贝到android手机上安装

2.ip选项填服务器IP地址, port填服务器端口(4430), dns服务器地区dns

3.点击启动

# 更新说明

## 2026.12

1.修复syn包识别错误，建立连接更稳定

2.数据传输隧道增加ipv6支持

3.更改循环代码，执行逻辑更好

4.优化遍历算法，满血读取数据

5.app修复UI切换bug, 增加i18n


## 2026.07

1.修复app多线程安全(数据缺失解决)

2.修复app用户验证崩溃问题


## 2026.06

1.增加更多icmp协议包的处理

2.初始化TCP连接优化，更快的连接速度

3.修复未连接成功TCP缓存内存未清理bug

4.修复代理过期检测bug


## 2026.05

1.修复未登录可执行bug

2.优化app断开信息

3.优化tcp通讯连接

4.更新tcp连接算法，更新task算法

5.更新app操作UI，解决断开bug

## 2026.03

1.app增加http代理功能，可http代理分享vpn网络

 说明：先安装build/yilianvpntunnel-release.apk, 启动两个软件的http代理，且yilianvpntunnel必须要一直在前台运行，上网设备代理填yilianvpntunnel的配置
 
2.http代理jvm优化，解决相应bug

3.发现socket资源管理bug

## 2026.02

1.修复内存管理bug(task多容器同步移除)

2.修复建立代理bug(Proxy端口号初始化错误)

3.修复用户验证bug

4.修复过期代理清除bug(清除时socket未关闭)

5.更新app功能

## 2025.08 

1.修复tcpproxy初始化连接错误
