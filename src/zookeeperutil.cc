#include "zookeeperutil.h"
#include "mprpcapplication.h"
#include "logger.h"

void global_watcher(zhandle_t *zh, int type, int state, const char *path,void *watcherCtx)
{
    if(type == ZOO_SESSION_EVENT) //回调的消息类型是和会话相关的消息类型
    {
        if(state == ZOO_CONNECTED_STATE) // zkclient和zkserver连接成功
        {
            sem_t *sem = (sem_t*)zoo_get_context(zh);
            sem_post(sem); // 释放信号量资源
        }
    }
}


ZkClient::ZkClient()
:m_zhandle(nullptr)
{

}
ZkClient::~ZkClient()
{
    if(nullptr != m_zhandle)
    {
        zookeeper_close(m_zhandle);
    }
}
// zkclient 启动链接zkserver
void ZkClient::start()
{
    std::string host = MprpcApplication::GetInstance().GetConfig().GetValue("zookeeperip");
    std::string port = MprpcApplication::GetInstance().GetConfig().GetValue("zookeeperport");
    std::string connstr = host + ":" + port; 


    /*
    zookeeper_mt :多线程版本
    zookeeper的api客户端程序提供了三个线程
    api调用线程
    网络io线程 pthread_create poll
    watch 回调线程 pthread_create
    
    */
   m_zhandle = zookeeper_init(connstr.c_str(),global_watcher,30000,nullptr,nullptr,0);
   if(nullptr == m_zhandle)
   {
        LOG_ERROR("zookeeper_init error!");
        exit(EXIT_FAILURE);
   }// 创建句柄资源成功，不是连接server成功

   sem_t sem;
   sem_init(&sem,0,0);
   zoo_set_context(m_zhandle, &sem);

   sem_wait(&sem); // 信号量资源为0，主线程阻塞
   LOG_INFO("zookeeper_init success!");
}
//在zkserver上根据指定的path创造znode节点
void ZkClient::create(const char *path, const char *data, int dataLen, int state)
{
    // 普通节点（无顺序） path_buf = path
    // 顺序节点 当 state 参数带上 ZOO_SEQUENCE，ZooKeeper 会自动在原路径末尾追加 10 位递增序号。
    char path_buf[128];
    int bufferlen = sizeof(path_buf);
    int flag;
    flag = zoo_exists(m_zhandle,path,0,nullptr);
    if(ZNONODE == flag )
    {
        flag = zoo_create(m_zhandle,path,data,dataLen,&ZOO_OPEN_ACL_UNSAFE,state,path_buf,bufferlen);
        if(flag == ZOK)
        {
            LOG_INFO("znode create success... path: %s",path);
        }
        else
        {
            LOG_ERROR("flag: %d, znode create error... path: %s", flag,path);
            exit(EXIT_FAILURE);
        }   
    }
}
// 根据参数指定的znode节点路径，获取znode节点的值
std::string ZkClient::GetData(const char *path)
{
    char buffer[64];
    int bufflen = sizeof(buffer);
    int flag = zoo_get(m_zhandle,path,0,buffer,&bufflen,nullptr);
    if(flag != ZOK)
    {
        LOG_ERROR("get znode error ... path: %s",path);
        return "";
    }
    else
    {
        return buffer;
    }
}