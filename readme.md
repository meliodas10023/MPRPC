mprpc框架，先执行init初始化配置参数

rpcprovider的使用者，rpc服务方法的发布方

class UserService

login 本地方法 -》 login rpc方法，将本地方法发布为远程设备可调用的rpc方法


login rpc方法 -- 重写protobuf提供的virtual虚函数
服务方如何知道要调用应用程序的哪个服务对象的哪个rpc方法， 要生成一张表，记录服务对象及其发布的所有服务方法
1从loginrequest获取参数
2执行本地login方法，获取返回值
3用上面返回值回填loginresponse
4一个回调，把loginresponse发送给rpc client



RpcController 是单次 RPC 调用的上下文载体，作用：
传递调用状态（成功 / 失败、错误信息）
支持取消 RPC 请求
记录调用耗时、追踪链路（扩展）
作为 CallMethod 固定入参，框架标准占位 / 传参载体
客户端：调用完 RPC 后，先判断 controller.Failed()，再解析响应
服务端：网络异常、参数非法、业务报错时，调用 SetFailed() 告知客户端
