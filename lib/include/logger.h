#pragma once 
#include "lockqueue.h"
#include <string>
// 定义宏
#define LOG_INFO(logmsgformat, ...) \
do \
{ \
    Logger &logger = Logger::getInstance(); \
    logger.setLogLevel(INFO); \
    char c[1024] = {0}; \
    snprintf(c, 1024, logmsgformat, ##__VA_ARGS__); \
    logger.Log(c); \
} while(0)


#define LOG_ERROR(logmsgformat, ...) \
do \
{ \
    Logger &logger = Logger::getInstance(); \
    logger.setLogLevel(ERROR); \
    char c[1024] = {0}; \
    snprintf(c, sizeof(c), logmsgformat, ##__VA_ARGS__); \
    logger.Log(c); \
} while(0)

enum LogLevel
{
    INFO, // 普通信息
    ERROR, // 错误信息
};

class Logger
{
public:
    // 设置日志级别
    void setLogLevel(int logLevel);
    // d单例
    static Logger& getInstance();
    // 写日志
    void Log(std::string msg);

private:
    int m_logLevel;
    LockQueue<std::string> m_lockQue;

    // 单例模式
    Logger();
    Logger(const Logger&) = delete;
    Logger& operator=(const Logger&) = delete;
    Logger(Logger&&) = delete;
    Logger& operator=(Logger&&) = delete;
};