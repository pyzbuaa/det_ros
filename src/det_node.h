#ifndef DET_NODE_
#define DET_NODE_

#include <ros/ros.h>
#include <sensor_msgs/Image.h>
#include <sensor_msgs/NavSatFix.h>
#include <cv_bridge/cv_bridge.h>
#include <opencv2/opencv.hpp>
#include <image_transport/image_transport.h>
#include <iostream>
#include <memory>

#include "yolov5.h"
#include "postprocess.h"


class DetNode {
public:
    DetNode();
    void imageCallback(const sensor_msgs::ImageConstPtr& msg);

private:
    ros::NodeHandle nh_;
    image_transport::ImageTransport it_;
    
    // 订阅者和发布者
    image_transport::Subscriber image_sub_;
    ros::Publisher det_pub_;
    
    // 话题名称
    std::string image_topic_;
    std::string det_topic_;

    // 推理库相关
    std::string model_path_;
    rknn_app_context_t rknn_app_ctx_;
};

#endif
