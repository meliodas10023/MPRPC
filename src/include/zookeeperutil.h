#pragma once 

#include <semaphore.h>
#include <zookeeper/zookeeper.h>
#include <string>

class ZkClient
{
public:
    ZkClient();
    ~ZkClient();
    // zkclient 启动链接zkserver
    void start();
    //在zkserver上根据指定的path创造znode节点
    void create(const char *path, const char *data, int dataLen, int state = 0);
    // 根据参数指定的znode节点路径，获取znode节点的值
    std::string GetData(const char *path);
private:
    zhandle_t *m_zhandle;
};