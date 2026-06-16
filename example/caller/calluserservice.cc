#include "user.pb.h"
#include "mprpcapplication.h"
#include <iostream>

int main(int argc, char** argv)
{
    // 初始化rpc服务
    MprpcApplication::Init(argc,argv);
    MprpcChannel channel;
    //调用rpc服务,演示调用远程发布的rpc方法login
    // 构造代理对象
    xsl::UserServiceRpc_Stub stub(new MprpcChannel()); 
    
    // rpc方法请求参数
    xsl::LoginRequest request;
    request.set_name("zhang san");
    request.set_pwd("123456");

    // rpc方法响应
    xsl::LoginResponse response;

    /*
    rpc远程调用login 
    底层通过channel_->CallMethod集中来做所用rpc方法调用的参数序列化和网络发送
    */ 
   // 底层是基类指针指向派生类同名覆盖方法
    MprpcController controller;
    stub.Login(&controller, &request, & response, nullptr);
    
    if(controller.Failed())
    {
        std::cout << "RPC failed: " << controller.ErrorText() << std::endl;
        return -1;
    }

    // 一次rpc调用完成，读调用的结果
    if(0 == response.result().errcode())
    {
        std::cout << "rpc login response success:" << response.success() << std::endl;
    }
    else
    {
        std::cout << "rpc login response error:" << response.result().errmsg()<< std::endl;
    }

    xsl::RegisterRequest regRequest;
    regRequest.set_id(2000);
    regRequest.set_name("lisi");
    regRequest.set_pwd("123456");

    xsl::RegisterResponse regResponse;

    stub.Register(nullptr,&regRequest,&regResponse,nullptr);
     // 一次rpc调用完成，读调用的结果
    if(0 == regResponse.result().errcode())
    {
        std::cout << "rpc reg response success:" << regResponse.success() << std::endl;
    }
    else
    {
        std::cout << "rpc reg response error:" << regResponse.result().errmsg()<< std::endl;
    }




    return 0;
}