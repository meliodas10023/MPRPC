#include <iostream>
#include <string>
#include "user.pb.h"
#include "mprpcapplication.h"
#include "rpcprovider.h"
#include "mprpccontroller.h"



class UserService:public xsl::UserServiceRpc
{
public:
    bool Login(std::string name, std::string pwd)
    {
        std::cout << "doing local service: Login" << std::endl;
        std::cout << "name:" << name << " pwd:" << pwd << std::endl;  
        return false;
    }

    bool Register(uint32_t id,std::string name, std::string pwd)
    {
        std::cout << "doing local service: Register" << std::endl;
        std::cout << "id:" << id << "name:" << name << " pwd:" << pwd << std::endl;
        return false;
    }

    //重写基类，callee,下面这些方法都是框架直接调用的
    void Login(::google::protobuf::RpcController* controller,
                       const ::xsl::LoginRequest* request,
                       ::xsl::LoginResponse* response,
                       ::google::protobuf::Closure* done)
    {
        // 框架给业务上报了请求参数LoginRequest,应用获取相应数据做本地业务
        std::string name = request->name();
        std::string pwd = request->pwd();

        //做本地业务
        bool login_result = Login(name, pwd);


        // 响应写入,包括错误码，错误消息，返回值
        xsl::ResultCode *rc = response->mutable_result();
        rc->set_errcode(0);
        rc->set_errmsg("");
        response->set_success(login_result);

        // 执行回调
        done->Run(); // 执行响应对象数据的序列化和网络发送（框架来完成）

    }               
    
    //重写基类，callee,下面这些方法都是框架直接调用的
    void Register(::google::protobuf::RpcController* controller,
                       const ::xsl::RegisterRequest* request,
                       ::xsl::RegisterResponse* response,
                       ::google::protobuf::Closure* done)
    {
        // 框架给业务上报了请求参数LoginRequest,应用获取相应数据做本地业务
        uint32_t id = request->id();
        std::string name = request->name();
        std::string pwd = request->pwd();

        //做本地业务
        bool ret = Register(id, name, pwd);


        // 响应写入,包括错误码，错误消息，返回值
        xsl::ResultCode *rc = response->mutable_result();
        rc->set_errcode(0);
        rc->set_errmsg("");
        response->set_success(ret);

        // 执行回调
        done->Run(); // 执行响应对象数据的序列化和网络发送（框架来完成）

    }                 

};

int main(int argc, char**argv)
{
    // 把本地服务发布到远程rpc服务
    // 调用框架的初始化操作
    MprpcApplication::Init(argc,argv);

    // provider是一个rpc网络服务对象，把UserService对象发布到rpc节点上
    RpcProvider provider;
    provider.NotifyService(new UserService());

    // 启动一个rpc服务发布节点,Run之后，进程进入阻塞状态，等待远程的rpc调用请求
    provider.run();

    return 0;



}