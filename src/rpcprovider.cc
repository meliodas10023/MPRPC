#include "rpcprovider.h"
#include "logger.h"
#include "zookeeperutil.h"


/*service_name ->service 描述
                        -》service * 记录服务对象
                        method_name,method成员方法
*/
// 这里是框架提供给外部使用的，可以发布rpc方法的函数接口
void RpcProvider::NotifyService(google::protobuf::Service *service)
{
    ServiceInfo service_info;

    // 获取描述信息
    const google::protobuf::ServiceDescriptor *pserviceDesc = service->GetDescriptor();
    // 获取服务的名字
    std::string serviceName = pserviceDesc->name();
    // 获取服务对象service的方法的数量
    int methodCnt = pserviceDesc->method_count();
    LOG_INFO("service_name: %s", serviceName.c_str());
    
    // 遍历该服务对象的方法
    for(int i = 0; i < methodCnt; i++)
    {
        const google::protobuf::MethodDescriptor *pmethodDesc = pserviceDesc->method(i);
        std::string methodName = pmethodDesc->name();
        service_info.m_methodMap.insert({methodName,pmethodDesc});
        LOG_INFO("method_name: %s", methodName.c_str());
    }
    service_info.m_service = service;
    m_serviceMap.insert({serviceName,service_info});
}

// 启动rpc服务节点，开始提供rpc远程网络调用服务
void RpcProvider::run()
{
// 字符串类型 IP
    std::string ip = MprpcApplication::GetInstance().GetConfig().GetValue("rpcserverip");
    // 整型端口
    uint16_t port = stoi(MprpcApplication::GetInstance().GetConfig().GetValue("rpcserverport"));
    muduo::net::InetAddress address(ip, port);

    // 创建TcpServer对象
    muduo::net::TcpServer server(&m_eventLoop,address,"RpcProvider");


    // 绑定连接回调和消息读写回调，分离了网络代码和业务代码
    server.setConnectionCallback(std::bind(&RpcProvider::OnConnection,this,std::placeholders::_1));

    server.setMessageCallback(std::bind(&RpcProvider::OnMessage,this,std::placeholders::_1,std::placeholders::_2,std::placeholders::_3));

    // 设置muduo库线程数量
    server.setThreadNum(4);//一主三副
    
    // 把当前rpc节点上要发布的服务全部注册到zk上面，让rpc client可以从zk上发现服务
    ZkClient zkCli;
    zkCli.start();
    //service_name为永久节点，method_name为临时性节点
    for(auto &sp : m_serviceMap)
    {
        std::string service_path = "/" + sp.first;
        zkCli.create(service_path.c_str(),"",0,0);
        for(auto &mp : sp.second.m_methodMap)
        {
            std::string method_path = service_path + "/" + mp.first;
            char method_path_data[128] = {0};
            sprintf(method_path_data,"%s:%d",ip.c_str(),port);
            zkCli.create(method_path.c_str(),method_path_data,strlen(method_path_data),ZOO_EPHEMERAL); // 临时性节点
        }
    }

    // rpc服务端准备启动，打印信息
    LOG_INFO("RpcProvider start service at ip: %s,port:%d",ip.c_str(),port);
    // 启动网络服务
    server.start();
    m_eventLoop.loop();
}


void RpcProvider::OnConnection(const muduo::net::TcpConnectionPtr& conn)
{
    if(!conn->connected()) // client远程调用结束
    {
        conn->shutdown();
    }
}

/*
在框架内部，RpcProvider和RpcConsumer协商好之间通信用的protobuf数据类型
service_name method_name args    定义proto的message类型，进行数据头的序列化和反序列化
                                 service_name method_name args_size
16UserServiceLoginzhang san123456   

header_size(4个字节) + header_str + args_str
10 "10"
10000 "1000000"
std::string   insert和copy方法 
*/
// 发布rpc的节点
void RpcProvider::OnMessage(const muduo::net::TcpConnectionPtr& conn, 
                            muduo::net::Buffer *buffer, 
                            muduo::Timestamp)
{   
    // 网络上接受的远程rpc调用请求的字节流 login args
    std::string recv_buf = buffer->retrieveAllAsString();

    // 从字节流中读取前四个字节的内容；
    uint32_t header_size_net= 0;
    // 指针类型之间二进制原地转换
    recv_buf.copy(reinterpret_cast<char*>(&header_size_net),4,0);
    uint32_t header_size = ntohl(header_size_net); // 网络序 → 主机序

    // 根据head_size读取数据头的原始字符流，反序列化数据，得道rpc请求的详细信息
    std::string rpc_header_str = recv_buf.substr(4,header_size);//uerserviceloginzhangsan123456
    mprpc::RpcHeader rpcHeader;
    std::string service_name;
    std::string method_name;
    uint32_t args_size;
    if(rpcHeader.ParseFromString(rpc_header_str))
    {
        //反序列化成功
        service_name = rpcHeader.service_name();
        method_name = rpcHeader.method_name();
        args_size = rpcHeader.args_size();
        // 重点：args_size 是 protobuf 解析出来的，【无需再转字节序】
    }
    else
    {
        LOG_ERROR("rpc_header_str: %s,parse error!",rpc_header_str.c_str());
        return;
    }
    // 获取rpc方法参数的字符流数据
    std::string args_str = recv_buf.substr(4+header_size,args_size);

    // 输出调试信息
    std::cout << "=======================================" << std::endl;
    std::cout << "header_size:" << header_size << std::endl;
    std::cout << "rpc_header_str:" << rpc_header_str << std::endl;
    std::cout << "service_name:" << service_name << std::endl;
    std::cout << "method_name:" << method_name << std::endl;
    std::cout << "args_str:" << args_str << std::endl;
    std::cout << "=======================================" << std::endl;

    // 获取service对象和method对象
    auto it = m_serviceMap.find(service_name);
    if(it == m_serviceMap.end())
    {
        LOG_ERROR("%s does not exist",service_name.c_str());
        return;
    }

    auto mit = it->second.m_methodMap.find(method_name);
    if(mit == it->second.m_methodMap.end())
    {
        LOG_ERROR("%s: %s   does not exist",service_name.c_str(),method_name.c_str());
        return;
    }

    // 获取service对象
    google::protobuf::Service *service = it->second.m_service;
    //获取method对象
    const google::protobuf::MethodDescriptor *method = mit->second;

    // 生成rpc方法调用的请求和响应参数
    // 都是从Message基类继承而来的,不能用智能指针
    google::protobuf::Message *request = service->GetRequestPrototype(method).New();
    // 反序列化：把网络二进制数据解析到 request 里
    if(!(request->ParseFromString(args_str)))
    {
        LOG_ERROR("request parse error, content: %s",args_str.c_str());
        return;
    }
    google::protobuf::Message *response = service->GetResponsePrototype(method).New();

    // 绑定closure的回调，类非静态成员函数，且带两个参数 
    // 也可以自定义派生类、Lambda 封装，完全替代 Protobuf 自带的 NewCallback，效果一致。
    // inline Closure* NewCallback(Class* object, void (Class::*method)(Arg1, Arg2),Arg1 arg1, Arg2 arg2) 
    // 显式指定模板参数，否则会出错
    google::protobuf:: Closure *done = google::protobuf::NewCallback<RpcProvider,
                                        const muduo::net::TcpConnectionPtr&,
                                        google::protobuf::Message*>
                                        (this, &RpcProvider::SendRpcResponse, 
                                            conn, 
                                            response);
    // 在框架上根据远程rpc请求，调用当前rpc节点发布的方法
    // UserService().Login(controller,request,response,done)
    service->CallMethod(method, nullptr,request,response,done);
}


void RpcProvider::SendRpcResponse(const muduo::net::TcpConnectionPtr &conn,google::protobuf::Message *response)
{
    std::string response_str;
    if(response->SerializeToString(&response_str))
    {
        // 序列化成功
        conn->send(response_str);
    }
    else
    {
        LOG_ERROR("serialize response_str error!");
    }

     // 释放堆内存
    delete response;
    //短链接
    conn->shutdown();
}