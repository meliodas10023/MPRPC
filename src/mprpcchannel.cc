#include "mprpcchannel.h"
#include <string>
#include <iostream>
#include <sys/types.h>          /* See NOTES */
#include <sys/socket.h>
#include <arpa/inet.h>
#include <netinet/in.h>
#include "mprpcapplication.h"
#include <memory>
#include "zookeeperutil.h"

void MprpcChannel::CallMethod(const google::protobuf::MethodDescriptor* method,
                    google::protobuf::RpcController* controller, 
                    const google::protobuf::Message* request,
                    google::protobuf::Message* response, 
                    google::protobuf::Closure* done)
{
    // 取出rpc调用服务
    const google::protobuf::ServiceDescriptor *service = method->service();
    std::string service_name = service->name();
    std::string method_name = method->name();

    // 获取参数的序列化字符长度
    uint32_t args_size = 0;
    std::string args_str;
    if(request->SerializeToString(&args_str))
    {
        args_size = args_str.size();
    }
    else
    {
        controller->SetFailed("serialize request error");
        return;
    }

    // 定义rpc的请求头
    mprpc::RpcHeader rpcHeader;
    rpcHeader.set_service_name(service_name);
    rpcHeader.set_method_name(method_name);
    rpcHeader.set_args_size(args_size);

    // 序列化请求头
    // 转成网络字节序
    uint32_t header_size = 0;
    std::string rpc_header_str;
    if(rpcHeader.SerializeToString(&rpc_header_str))
    {
        header_size = rpc_header_str.size();
    }
    else
    {
        controller->SetFailed("serialize rpc header error!" );
        return;

    }

    uint32_t header_size_net = htonl(header_size);

    // 组织待发送的rpc请求字符串
    std::string send_rpc_str;
    send_rpc_str.insert(0,std::string(reinterpret_cast<char*>(&header_size_net),4));
    send_rpc_str += rpc_header_str;
    send_rpc_str += args_str;

    // 打印调试信息
    std::cout << "============================================" << std::endl;
    std::cout << "header_size: " << header_size << std::endl; 
    std::cout << "rpc_header_str: " << rpc_header_str << std::endl; 
    std::cout << "service_name: " << service_name << std::endl; 
    std::cout << "method_name: " << method_name << std::endl; 
    std::cout << "args_str: " << args_str << std::endl; 
    std::cout << "============================================" << std::endl;

    // 不同于服务端的高并发，此处客户端只需要简单的socket编程即可
    int clientfd = socket(AF_INET,SOCK_STREAM,0);
    if(-1 == clientfd)
    {
        controller->SetFailed( "create socket error!");
        return;
    }

    //  用 unique_ptr 托管 fd，自定义删除器：析构时自动 close
    auto fdDeleter = [](int* fd) {
        if(*fd >= 0)
        {
            close(*fd);
        }
    };
    std::unique_ptr<int,decltype(fdDeleter)> sockFd(&clientfd,fdDeleter);
    //读取配置信息
    // std::string ip = MprpcApplication::GetInstance().GetConfig().GetValue("rpcserverip");
    // uint32_t port = stoi(MprpcApplication::GetInstance().GetConfig().GetValue("rpcserverport"));
    ZkClient zkCli;
    zkCli.start();
    std::string method_path = "/" + service_name + "/" + method_name;
    std::string host_data = zkCli.GetData(method_path.c_str());
    if(host_data == "")
    {
        controller->SetFailed(method_path + "does not exist!");
        return;
    }
    int idx = host_data.find(":");
    if(-1 == idx)
    {
        controller->SetFailed(method_path + "address is valid");
        return;
    }
    std::string ip = host_data.substr(0,idx);
    uint16_t port = stoi(host_data.substr(idx+1,host_data.size()-idx));


    struct sockaddr_in server_addr;
    server_addr.sin_family = AF_INET;
    server_addr.sin_port = htons(port);
    server_addr.sin_addr.s_addr = inet_addr(ip.c_str());

    // 链接rpc服务节点
    if(-1 == connect(clientfd,(struct sockaddr*)&server_addr,sizeof(server_addr)))
    {
        
        controller->SetFailed( "connect error!");
        return;
    }
    // 发送rpc请求
    if(-1 == send(clientfd,send_rpc_str.c_str(),send_rpc_str.size(),0))
    {

        controller->SetFailed("send error!");
        return;
    }
    // 接收rpc响应值
    char recv_buf[1024] ={0};
    int recv_size = 0;
    if(-1 == (recv_size = recv(clientfd,recv_buf,1024,0)))
    {
  
        controller->SetFailed("recv error!");
        return;
    }

    // 反序列化rpc调用的响应数据
    if(!response->ParseFromArray(recv_buf,recv_size))
    {
        controller->SetFailed("response parse error!");
        return;
    }


}