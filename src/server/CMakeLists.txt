# 定义一个SRC_LIST变量，包含了该目录下的所有源文件
# 查找当前目录下的所有 .cpp 文件并添加到 SRC_LIST
aux_source_directory(. SRC_LIST)
aux_source_directory(./db DB_LIST)
aux_source_directory(./model MODEL_LIST)
aux_source_directory(./redis REDIS_LIST)
# aux_source_directory(${CMAKE_CURRENT_SOURCE_DIR} SRC_LIST)

#生成可执行文件
add_executable(ChatServer ${SRC_LIST} ${DB_LIST}  ${MODEL_LIST} ${REDIS_LIST})

target_link_libraries(ChatServer muduo_net muduo_base mysqlclient hiredis pthread)