#include <iostream>
#include <string>
#include "friend.pb.h"
#include "mprpcapplication.h"
#include "rpcprovider.h"
#include <vector>
#include "mprpccontroller.h"
#include "logger.h"



class FriendService:public xsl::FriendServiceRpc
{
public:
   std::vector<xsl::User> GetFriendLists(uint32_t id)
    {
        std::cout << "doing local service: GetFriendLists" << std::endl;
        std::cout << "query user id: " << id << std::endl;  
        
        // 模拟业务
        std::vector<xsl::User> friend_list;
        // 好友1
        xsl::User u1;
        u1.set_id(1001);
        u1.set_name("zhang san");  // proto 中 bytes 对应 C++ std::string，直接赋值即可
        u1.set_gender(xsl::User_Gender_Male);
        friend_list.push_back(u1);

        // 好友2
        xsl::User u2;
        u2.set_id(1002);
        u2.set_name("li si");
        u2.set_gender(xsl::User_Gender_Famale); // 和proto拼写保持一致：Famale
        friend_list.push_back(u2);

        // 好友3
        xsl::User u3;
        u3.set_id(1003);
        u3.set_name("wang wu");
        u3.set_gender(xsl::User_Gender_Male);
        friend_list.push_back(u3);

        return friend_list;
    }

 //重写基类RPC方法：框架收到请求后自动调用
    void GetFriendLists(::google::protobuf::RpcController* controller,
                       const ::xsl::GetFriendListsRequest* request,
                       ::xsl::GetFriendListsResponse* response,
                       ::google::protobuf::Closure* done)
    {
        if (request->id() <= 0)
        {
            // 标记RPC调用失败，附带原因
            controller->SetFailed("invalid user id");
            done->Run();
            return;
        }
        uint32_t id = request->id();

        std::vector<xsl::User> friend_list = GetFriendLists(id);

        response->mutable_result()->set_errcode(0);
        response->mutable_result()->set_errmsg("");

        // 填充 repeated 好友数组
        for(const auto& user : friend_list)
        {
            xsl::User* new_friend = response->add_friends();
            new_friend->CopyFrom(user);
        }


        done->Run();



    }
};


int main(int argc , char** argv)
{

    // 初始化RPC框架
    MprpcApplication::Init(argc, argv);

    // 把 FriendService 服务发布到RPC节点
    RpcProvider provider;
    provider.NotifyService(new FriendService());
    // 启动RPC服务，进入阻塞等待远程调用
    provider.run();

    return 0;
}
