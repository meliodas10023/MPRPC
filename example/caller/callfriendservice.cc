#include "friend.pb.h"
#include "mprpcapplication.h"
#include <iostream>


int main(int argc, char** argv)
{
    // 初始化rpc服务
    MprpcApplication::Init(argc,argv);
    MprpcChannel channel;
    //调用rpc服务,演示调用远程发布的rpc方法login
    // 构造代理对象
    xsl::FriendServiceRpc_Stub stub(new MprpcChannel()); 
    
    // rpc方法请求参数
    xsl::GetFriendListsRequest request;
    request.set_id(100);


    // rpc方法响应
    xsl::GetFriendListsResponse response;

    /*
    rpc远程调用login 
    底层通过channel_->CallMethod集中来做所用rpc方法调用的参数序列化和网络发送
    */ 
   // 底层是基类指针指向派生类同名覆盖方法
    MprpcController controller;
    stub.GetFriendLists(&controller, &request, &response, nullptr); 
    if(controller.Failed())
    {
        std::cout << "RPC failed: " << controller.ErrorText() << std::endl;
        return -1;
    }
    else
    {
        // 一次rpc调用完成，读调用的结果
        if(0 == response.result().errcode())
        {
            std::cout << "rpc login response success:" << response.result().errcode() << std::endl;
            // 遍历打印好友列表
            std::cout << "friend count: " << response.friends_size() << std::endl;

            for(int i = 0; i < response.friends_size(); i++)
            {
                const xsl::User &user = response.friends(i);
                std::cout << "id: " << user.id() 
                        << " name: " << user.name() 
                        << " gender: " << user.gender() << std::endl;
            }

        }

        
        else
        {
            std::cout << "rpc login response error:" << response.result().errmsg()<< std::endl;
        }
    }

    

    return 0;
}