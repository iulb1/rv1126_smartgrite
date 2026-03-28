import tkinter as tk
from tkinter import ttk
import socket

class NetworkConfig:
    def __init__(self, host="192.168.10", port=1969, username="myself", password="password", local_port=22414):
        self.host = host
        self.port = port
        self.username = username
        self.password = password
        self.local_port = local_port
        self.socket = None

    def connect(self):
        self.socket = socket.socket(socket.AF_INET, socket.SOCK_STREAM)
        self.socket.connect((self.host, self.port))
        print("Connected to server at", self.host, ":", self.port)

    def disconnect(self):
        if self.socket:
            self.socket.close()
            print("Disconnected from server")

class MainForm(tk.Tk):
    def __init__(self):
        super().__init__()
        self.title("MainForm")
        self.geometry("800x600")

        # 网络配置部分
        self.network_config = NetworkConfig()
        self.create_network_config_ui()

        # 在线客户端列表
        self.client_list = tk.Listbox(self)
        self.client_list.pack()

        # 聊天部分
        self.chat_box = tk.Text(self, height=10)
        self.chat_box.pack()
        self.send_button = tk.Button(self, text="发送", command=self.send_chat)
        self.send_button.pack()

        # 测试按钮
        self.test_button = tk.Button(self, text="测试", command=self.test_connection)
        self.test_button.pack()

        # 抄表地址和按钮
        self.meter_address = tk.Entry(self)
        self.meter_address.pack()
        self.read_message_button = tk.Button(self, text="读取消息", command=self.read_message)
        self.read_message_button.pack()

    def create_network_config_ui(self):
        # 这里可以添加输入框和按钮来配置网络连接
        pass

    def send_chat(self):
        # 这里可以添加代码来发送聊天消息
        pass

    def test_connection(self):
        # 这里可以添加代码来测试连接
        pass

    def read_message(self):
        # 这里可以添加代码来读取消息
        pass

# 主程序
if __name__ == "__main__":
    app = MainForm()
    app.mainloop()
