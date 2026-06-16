set(USER_SRC_LIST userservice.cc ../user.pb.cc)
set(FRIEND_SRC_LIST friendservice.cc ../friend.pb.cc)

add_executable(provider_user ${USER_SRC_LIST})
add_executable(provider_friend ${FRIEND_SRC_LIST})


target_link_libraries(provider_user mprpc protobuf)
target_link_libraries(provider_friend mprpc protobuf)