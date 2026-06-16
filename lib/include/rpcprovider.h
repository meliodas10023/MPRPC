#pragma once
#include <iostream>
#include <google/protobuf/service.h>
#include "mprpcapplication.h"
#include <string>
#include <google/protobuf/descriptor.h>  
#include <muduo/net/TcpServer.h>
#include <muduo/net/EventLoop.h>
#include <muduo/net/InetAddress.h>
#include <muduo/net/TcpConnection.h>
#include <muduo/net/Buffer.h>
#include "rpcheader.pb.h"


// 框架提供的专门发布rpc服务的网络对象类
class RpcProvider
{
public:
    // 这里是框架提供给外部使用的，可以发布rpc方法的函数接口
    void NotifyService(google::protobuf::Service *service);

    // 启动rpc服务节点，开始提供rpc远程网络调用服务
    void run();

private:


    struct ServiceInfo
    {
        google::protobuf::Service *m_service; // 保存服务对象
        std::unordered_map<std::string, const google::protobuf::MethodDescriptor*> m_methodMap; // 保存服务方法
    };

    // service_name与service信息
    std::unordered_map<std::string, ServiceInfo> m_serviceMap;
    //组合eventloop
    muduo::net::EventLoop m_eventLoop;

    // 执行连接回调
    void OnConnection(const muduo::net::TcpConnectionPtr&);

    // 执行消息读写回调
    void OnMessage(const muduo::net::TcpConnectionPtr&, muduo::net::Buffer*, muduo::Timestamp);
    
    // closure回调操作，序列化rpc响应和网络发送
    void SendRpcResponse(const muduo::net::TcpConnectionPtr&,google::protobuf::Message*);

};