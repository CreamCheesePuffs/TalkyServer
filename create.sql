CREATE DATABASE IF NOT EXISTS talky
DEFAULT CHARACTER SET utf8mb4
COLLATE utf8mb4_general_ci;

CREATE TABLE IF NOT EXISTS t_user (
    f_user_id BIGINT NOT NULL AUTO_INCREMENT COMMENT '用户ID',
    f_username VARCHAR(64) NOT NULL COMMENT '用户名',
    f_nickname VARCHAR(64) NOT NULL COMMENT '昵称',
    f_password VARCHAR(128) NOT NULL COMMENT '密码',
    f_create_time BIGINT NOT NULL COMMENT '创建时间戳',
    PRIMARY KEY (f_user_id),
    UNIQUE KEY uk_username (f_username)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COMMENT='用户表';

CREATE TABLE IF NOT EXISTS t_user (
    f_user_id BIGINT NOT NULL AUTO_INCREMENT COMMENT '用户ID',
    f_username VARCHAR(64) NOT NULL COMMENT '用户名',
    f_nickname VARCHAR(64) NOT NULL COMMENT '昵称',
    f_password VARCHAR(128) NOT NULL COMMENT '密码',
    f_create_time BIGINT NOT NULL COMMENT '创建时间戳',
    PRIMARY KEY (f_user_id),
    UNIQUE KEY uk_username (f_username)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COMMENT='用户表';

CREATE TABLE IF NOT EXISTS t_friend (
    f_id BIGINT NOT NULL AUTO_INCREMENT COMMENT '主键ID',
    f_user_id BIGINT NOT NULL COMMENT '用户ID',
    f_friend_id BIGINT NOT NULL COMMENT '好友用户ID',
    f_create_time BIGINT NOT NULL COMMENT '创建时间戳',
    PRIMARY KEY (f_id),
    UNIQUE KEY uk_user_friend (f_user_id, f_friend_id),
    KEY idx_user_id (f_user_id)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COMMENT='好友关系表';

CREATE TABLE IF NOT EXISTS t_message (
    f_msg_id BIGINT NOT NULL AUTO_INCREMENT COMMENT '消息ID',
    f_chat_key VARCHAR(64) NOT NULL COMMENT '会话键，如 user_1_2 或 notify_2',
    f_sender_id BIGINT NOT NULL DEFAULT 0 COMMENT '发送方用户ID，系统可为0',
    f_receiver_id BIGINT NOT NULL COMMENT '接收方用户ID',
    f_msg_type INT NOT NULL DEFAULT 1 COMMENT '消息类型: 1文本 2系统通知 3好友申请 4好友通过',
    f_content TEXT NOT NULL COMMENT '消息内容',
    f_extra TEXT NULL COMMENT '扩展信息(JSON字符串)',
    f_is_read TINYINT NOT NULL DEFAULT 0 COMMENT '是否已读: 0未读 1已读',
    f_status TINYINT NOT NULL DEFAULT 0 COMMENT '消息状态: 0正常 1撤回 2删除',
    f_send_time BIGINT NOT NULL COMMENT '发送时间戳',
    PRIMARY KEY (f_msg_id),
    KEY idx_chatkey_time (f_chat_key, f_send_time),
    KEY idx_receiver_read_time (f_receiver_id, f_is_read, f_send_time),
    KEY idx_sender_id (f_sender_id)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COMMENT='消息表(含聊天消息与通知)';
