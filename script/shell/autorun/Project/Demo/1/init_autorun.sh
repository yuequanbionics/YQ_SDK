#!/bin/bash

# 默认服务名
SERVICE_NAME="autorun_demo"

# 解析参数
if [ $# -eq 1 ]; then
    # 只传了 true/false，使用默认服务名
    user_input=$(echo "$1" | tr '[:upper:]' '[:lower:]')
elif [ $# -eq 2 ]; then
    # 传入 服务名 + true/false
    SERVICE_NAME="$1"
    user_input=$(echo "$2" | tr '[:upper:]' '[:lower:]')
else
    echo "用法: $0 [service_name] <true|false>"
    echo "示例："
    echo "  $0 myservice true"
    echo "  $0 <true|false>          # 使用默认名 autorun_demo 开关"
    exit 1
fi

# 校验开关参数
if [ "$user_input" != "true" ] && [ "$user_input" != "false" ]; then
    echo "错误：最后一个参数必须是 true 或 false"
    echo "用法: $0 [service_name] <true|false>"
    exit 1
fi

SERVICE_FILE="/etc/systemd/system/${SERVICE_NAME}.service"

# 获取当前用户名
CURRENT_USER=$(whoami)

# 获取当前脚本的绝对路径（无论从哪里调用）
SCRIPT_DIR=$(dirname "$(readlink -f "$0")")
SCRIPT_PATH="$SCRIPT_DIR/autorun.sh"

# 检查脚本是否存在（开启的时候才校验，关闭允许脚本不存在）
if [ "$user_input" = "true" ] && [ ! -f "$SCRIPT_PATH" ]; then
    echo "错误：未找到 autorun.sh 脚本"
    echo "请确保此脚本与 autorun.sh 在同一目录"
    exit 1
fi

# false：停止、禁用服务
if [ "$user_input" = "false" ]; then
    echo "输入为 false，正在关闭 ${SERVICE_NAME}.service 自启动..."
    sudo systemctl disable "${SERVICE_NAME}.service"
    sudo systemctl stop "${SERVICE_NAME}.service"
    echo "已执行：sudo systemctl disable ${SERVICE_NAME}.service"
    exit 0
fi

# true 分支：部署服务
echo "参数为 true，准备部署服务：$SERVICE_NAME"

# 检查并杀死正在运行的脚本实例
if pgrep -f "$SCRIPT_PATH" > /dev/null; then
    echo "发现正在运行的 $SCRIPT_PATH 实例，正在停止..."
    sudo pkill -f "$SCRIPT_PATH"
    sleep 1  # 等待进程完全停止
fi

# 生成服务单元内容
SERVICE_CONTENT="[Unit]
# 服务描述信息，systemctl status 会展示
Description=AutoRun Service - ${SERVICE_NAME}
# 依赖：在 network.target 就绪之后再启动本服务（等网络就绪）
After=network.target

[Service]
# simple：主进程就是 ExecStart 启动的程序，最常用
Type=simple
# 要运行的程序/脚本完整路径
ExecStart=$SCRIPT_PATH
# 进程异常退出时自动重启
Restart=always
# 进程退出后，间隔 10 秒再尝试重启
RestartSec=10s
# 时间窗口：60 秒内最多尝试启动多少次
StartLimitInterval=60s
# 最多连续失败启动 3 次，超过则不再继续重试
StartLimitBurst=3
# 以哪个系统用户运行这个服务
User=$CURRENT_USER
# 程序运行时的工作目录（相对路径会基于这个目录）
WorkingDirectory=$SCRIPT_DIR

[Install]
# 执行 systemctl enable 时，把这个服务关联到 multi-user.target（多用户正常开机模式）
WantedBy=multi-user.target"

# 写入服务文件
echo "$SERVICE_CONTENT" | sudo tee "$SERVICE_FILE" > /dev/null

# 设置权限
sudo chmod 644 "$SERVICE_FILE"

# 重载、启用、启动
sudo systemctl daemon-reload
sudo systemctl enable "${SERVICE_NAME}.service"
sudo systemctl start "${SERVICE_NAME}.service"

# 输出信息
echo -e "\n服务已配置完成！"
echo "======================================"
echo "服务名称: $SERVICE_NAME"
echo "服务文件路径: $SERVICE_FILE"
echo "运行用户: $CURRENT_USER"
echo "启动脚本: $SCRIPT_PATH"
echo "工作目录: $SCRIPT_DIR"
echo "======================================"
echo -e "\n使用以下命令管理服务："
echo "启动服务: sudo systemctl start ${SERVICE_NAME}.service"
echo "停止服务: sudo systemctl stop ${SERVICE_NAME}.service"
echo "查看状态: sudo systemctl status ${SERVICE_NAME}.service"
echo "查看日志: journalctl -u ${SERVICE_NAME}.service -f"
echo "查看日志: watch -n0.1 systemctl status ${SERVICE_NAME}.service"
