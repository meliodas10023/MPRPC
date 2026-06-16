#include "logger.h"
#include <time.h>
#include <iostream>

Logger::Logger()
{
    // 启动写日志线程
    std::thread writeLog([this](){
        for(;;)
        {
            // 获取当前的日期，然后取日志信息，写入相应的日志文件当中 a+
            time_t now = time(nullptr);
            tm nowtm;
            localtime_r(&now,&nowtm);
            char file_name[128] = {0};
            snprintf(file_name,sizeof(file_name),
            "%d-%d-%d-log.txt",
             nowtm.tm_year + 1900,
            nowtm.tm_mon + 1,
            nowtm.tm_mday);

            //写日志文件
            FILE *pf = fopen(file_name, "a+");
            if(pf == nullptr)
            {
                std::cout << "logger file : " << file_name << " open error!" << std::endl;
                exit(EXIT_FAILURE);
            }

            std::string msg = m_lockQue.pop();
            char time_buf[128] = {0};
            snprintf(time_buf,sizeof(time_buf),
                    "%d:%d:%d =>[%s]",
                    nowtm.tm_hour, 
                    nowtm.tm_min, 
                    nowtm.tm_sec,
                (m_logLevel == INFO ? "info" :"error"));
            msg.insert(0,time_buf);
            msg.append("\n");
            fputs(msg.c_str(), pf);
            fclose(pf);
        }
    }
);
    writeLog.detach();
}
// 单例
Logger& Logger::getInstance()
{
    static Logger logger;
    return logger;
}

 // 设置日志级别
void Logger::setLogLevel(int logLevel)
{
    m_logLevel = logLevel;
}

// 写日志,把日志写入lockque缓冲区中
void Logger::Log(std::string msg)
{
    m_lockQue.push(msg);
}