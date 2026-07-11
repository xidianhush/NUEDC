import serial
import matplotlib.pyplot as plt
from matplotlib.animation import FuncAnimation
from collections import deque
import time
import subprocess
import re

# 配置参数
BAUD_RATE = 9600   # HC-05默认波特率
MAX_POINTS = 200   # 显示的最大数据点数

def scan_bluetooth_devices():
    """扫描附近的蓝牙设备"""
    try:
        result = subprocess.run(['powershell', '-Command', 'Get-PnpDevice -Class Bluetooth'], 
                              capture_output=True, text=True)
        devices = []
        for line in result.stdout.split('\n'):
            if 'HC-05' in line or '蓝牙' in line:
                match = re.search(r'\(COM\d+\)', line)
                if match:
                    devices.append({
                        'name': line.split(':')[-1].strip(),
                        'com_port': match.group(0)[1:-1]
                    })
        return devices
    except Exception as e:
        print(f"扫描蓝牙设备出错: {e}")
        return []

def connect_bluetooth(com_port):
    """连接指定COM端口的蓝牙设备"""
    try:
        print(f"尝试连接 {com_port}...")
        return serial.Serial(com_port, BAUD_RATE, timeout=1)
    except serial.SerialException as e:
        print(f"连接失败: {e}")
        return None

# 初始化数据缓冲区
data_buffer = deque(maxlen=MAX_POINTS)
timestamps = deque(maxlen=MAX_POINTS)

# 初始化图表
plt.style.use('ggplot')
fig, ax = plt.subplots()
line, = ax.plot([], [], 'b-')
ax.set_title('Bluetooth data real-time waveform')
ax.set_xlabel('time')
ax.set_ylabel('numerical value')
ax.grid(True)

def init():
    ax.set_xlim(0, 10)
    ax.set_ylim(0, 1024)  # 假设数据范围是0-1024
    return line,

def update(frame):
    # 更新图表数据
    line.set_data(timestamps, data_buffer)
    
    # 自动调整X轴范围
    if len(timestamps) > 1:
        ax.set_xlim(timestamps[0], timestamps[-1])
    
    return line,

def read_serial():
    # 扫描可用的蓝牙设备
    devices = scan_bluetooth_devices()
    if not devices:
        print("未找到HC-05蓝牙设备")
        return
    
    print("找到以下蓝牙设备:")
    for i, dev in enumerate(devices, 1):
        print(f"{i}. {dev['name']} ({dev['com_port']})")
    
    # 自动选择第一个HC-05设备
    selected = devices[0]
    print(f"自动选择: {selected['name']} ({selected['com_port']})")
    
    try:
        ser = connect_bluetooth(selected['com_port'])
        if not ser:
            return
            
        start_time = time.time()
        
        while True:
            if ser.in_waiting:
                try:
                    # 读取并解析数据 (假设数据格式为"123\n")
                    data = ser.readline().decode('ascii').strip()
                    value = int(data)
                    
                    # 存储数据
                    current_time = time.time() - start_time
                    data_buffer.append(value)
                    timestamps.append(current_time)
                    
                except (ValueError, UnicodeDecodeError):
                    continue
                    
    except serial.SerialException as e:
        print(f"串口错误: {e}")
    except KeyboardInterrupt:
        print("程序终止")
    finally:
        if 'ser' in locals() and ser.is_open:
            ser.close()

if __name__ == "__main__":
    # 启动串口读取线程
    import threading
    thread = threading.Thread(target=read_serial, daemon=True)
    thread.start()
    
    # 启动动画
    ani = FuncAnimation(fig, update, init_func=init, blit=True, interval=50)
    plt.show()
