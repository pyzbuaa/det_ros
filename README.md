# det_ros

RK3588 上运行的 ROS 目标检测节点。节点订阅相机图像，调用外部 `libdet.so` / RKNN YOLOv5 推理库，并发布 `vision_msgs/Detection2DArray` 检测结果。

## 1. 功能

- 订阅图像话题，默认：`/camera/image_raw`
- 支持输入编码：`rgb8`、`bgr8`
- 发布检测结果，默认：`/det`
- 消息类型：`vision_msgs/Detection2DArray`
- 支持 `roslaunch` 启动；本机启动时不需要单独运行 `roscore`

## 2. 依赖

板端需要安装 ROS Noetic 及以下 ROS 包：

```bash
sudo apt update
sudo apt install ros-noetic-vision-msgs ros-noetic-cv-bridge ros-noetic-image-transport
```

还需要准备外部检测库和 OpenCV：

- OpenCV CMake 配置目录，默认：`/home/firefly/workspace/3rdParty/opencv/opencv-linux-aarch64/share/OpenCV`
- 检测库头文件目录，默认：`/home/firefly/workspace/det/include`
- 检测库动态库，默认：`/home/firefly/workspace/det/lib/libdet.so`
- RKNN 模型文件，例如：`/home/firefly/workspace/det/model/yolov5.rknn`

如果路径不同，编译时通过 CMake 参数覆盖。

## 3. 编译

推荐使用标准 catkin 工作空间结构：

```text
det_ws/
  src/
    det_ros/
```

编译：

```bash
cd ~/ws/det_ws
catkin_make
source devel/setup.bash
```

如果当前包已经在 `/home/pyz/ws/det_ws/det_ros`，但工作空间还没有 `src/` 目录，可以用软链接接入标准布局：

```bash
mkdir -p ~/catkin_ws/src
ln -s /home/pyz/ws/det_ws/det_ros ~/catkin_ws/src/det_ros
cd ~/catkin_ws
catkin_make
source devel/setup.bash
```

如果 OpenCV 或检测库路径不是默认值：

```bash
cd ~/catkin_ws
catkin_make \
  -DOpenCV_DIR=/your/opencv/share/OpenCV \
  -DDET_DIR=/your/det/include \
  -DDET_LIBS=/your/det/lib/libdet.so
source devel/setup.bash
```

例如使用当前目录旁边的 `detection_rk3588` 头文件和 OpenCV 时：

```bash
catkin_make \
  -DOpenCV_DIR=/home/pyz/ws/det_ws/detection_rk3588/3rdParty/opencv/opencv-linux-aarch64/share/OpenCV \
  -DDET_DIR=/home/pyz/ws/det_ws/detection_rk3588/include \
  -DDET_LIBS=/path/to/libdet.so
```

如果运行时找不到 `libdet.so`，先设置动态库路径：

```bash
export LD_LIBRARY_PATH=/your/det/lib:$LD_LIBRARY_PATH
```

也可以把该命令加入 `~/.bashrc`。

## 4. roslaunch 启动

推荐使用 `roslaunch`。本机启动时，`roslaunch` 会自动启动 ROS master，不需要单独执行 `roscore`。

```bash
source ~/catkin_ws/devel/setup.bash
roslaunch det det.launch model_path:=/home/firefly/workspace/det/model/yolov5.rknn
```

指定输入和输出话题：

```bash
roslaunch det det.launch \
  image_topic:=/camera/image_raw \
  det_topic:=/det \
  model_path:=/home/firefly/workspace/det/model/yolov5.rknn
```

## 5. rosrun 启动

也可以使用 `rosrun`：

```bash
source ~/catkin_ws/devel/setup.bash
rosrun det det_node \
  _image_topic:=/camera/image_raw \
  _det_topic:=/det \
  _model_path:=/home/firefly/workspace/det/model/yolov5.rknn
```

使用 `rosrun` 时需要先启动 ROS master：

```bash
roscore
```

## 6. 检查

查看节点是否运行：

```bash
rosnode list
```

查看检测结果：

```bash
rostopic echo /det
```

查看图像话题编码：

```bash
rostopic echo -n 1 /camera/image_raw/encoding
```

## 7. 常见问题

### 找不到 vision_msgs

安装依赖：

```bash
sudo apt install ros-noetic-vision-msgs
```

### 找不到 OpenCVConfig.cmake

确认 `OpenCV_DIR` 指向包含 `OpenCVConfig.cmake` 的目录，然后重新编译：

```bash
catkin_make -DOpenCV_DIR=/your/opencv/share/OpenCV
```

### 找不到 yolov5.h 或 postprocess.h

确认 `DET_DIR` 指向检测库头文件目录：

```bash
catkin_make -DDET_DIR=/your/det/include
```

### 运行时报 libdet.so 找不到

设置动态库路径：

```bash
export LD_LIBRARY_PATH=/your/det/lib:$LD_LIBRARY_PATH
```
