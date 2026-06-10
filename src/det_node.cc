#include "det_node.h"

#include <vision_msgs/Detection2DArray.h>
#include <vision_msgs/Detection2D.h>
#include <vision_msgs/BoundingBox2D.h>
#include <vision_msgs/ObjectHypothesisWithPose.h>

#include <sensor_msgs/image_encodings.h>

#include <limits>


DetNode::DetNode() : nh_("~"), it_(nh_) {
    // 从参数服务器获取配置
    nh_.param<std::string>("image_topic", image_topic_, "/camera/image_raw");
    nh_.param<std::string>("det_topic", det_topic_, "/det");
    nh_.param<std::string>("model_path", model_path_, "");

    // 初始化订阅者和发布者
    image_sub_ = it_.subscribe(image_topic_, 10, &DetNode::imageCallback, this);
    det_pub_ = nh_.advertise<vision_msgs::Detection2DArray>(det_topic_, 10);

    // init model
    memset(&rknn_app_ctx_, 0, sizeof(rknn_app_context_t));

    if (model_path_.empty()) {
        ROS_ERROR("model_path is empty. Please set the private parameter '~model_path'.");
        ros::shutdown();
        return;
    }

    int ret;
    ret = init_yolov5_model(model_path_.c_str(), &rknn_app_ctx_);
    if (ret != 0) {
        ROS_ERROR("init_yolov5_model fail! ret=%d model_path=%s\n", ret, model_path_.c_str());
        ros::shutdown();
        return;
    }

    ROS_INFO("Det node initialized.");
    ROS_INFO("Subscribing to image topic: %s", image_topic_.c_str());
    ROS_INFO("Publishing Det to topic: %s", det_topic_.c_str());
}

void DetNode::imageCallback(const sensor_msgs::ImageConstPtr& imgMsg) {
    if (!imgMsg) {
        ROS_WARN("Empty input image message.");
        return;
    }

    vision_msgs::Detection2DArray outputs;
    outputs.header.stamp = imgMsg->header.stamp;
    outputs.header.frame_id = imgMsg->header.frame_id;

    image_buffer_t src_image;
    memset(&src_image, 0, sizeof(image_buffer_t));

    cv_bridge::CvImageConstPtr cv_ptr;
    cv::Mat rgb_image;
    try {
        if (imgMsg->encoding == sensor_msgs::image_encodings::RGB8) {
            cv_ptr = cv_bridge::toCvShare(imgMsg, sensor_msgs::image_encodings::RGB8);
            rgb_image = cv_ptr->image;
        }
        else if (imgMsg->encoding == sensor_msgs::image_encodings::BGR8) {
            cv_ptr = cv_bridge::toCvShare(imgMsg, sensor_msgs::image_encodings::BGR8);
            cv::cvtColor(cv_ptr->image, rgb_image, cv::COLOR_BGR2RGB);
        }
        else {
            ROS_WARN("Unsupported image encoding: %s. Only rgb8 and bgr8 are supported.", imgMsg->encoding.c_str());
            return;
        }
    }
    catch (const cv_bridge::Exception& e) {
        ROS_ERROR("cv_bridge exception: %s", e.what());
        return;
    }

    if (!rgb_image.isContinuous()) {
        rgb_image = rgb_image.clone();
    }

    if (rgb_image.empty()) {
        ROS_WARN("Empty input image.");
        return;
    }

    if (rgb_image.total() * rgb_image.elemSize() > static_cast<size_t>(std::numeric_limits<int>::max()) ||
        rgb_image.step > static_cast<size_t>(std::numeric_limits<int>::max())) {
        ROS_ERROR("Image is too large for image_buffer_t.size.");
        return;
    }

    {
        src_image.format = IMAGE_FORMAT_RGB888;
        src_image.virt_addr = rgb_image.data;
        src_image.width = rgb_image.cols;
        src_image.height = rgb_image.rows;
        src_image.width_stride = static_cast<int>(rgb_image.step);
        src_image.height_stride = rgb_image.rows;
        src_image.size = static_cast<int>(rgb_image.total() * rgb_image.elemSize());
    }

    // inference
    object_detect_result_list od_results;
    memset(&od_results, 0, sizeof(object_detect_result_list));
    int ret = 0;
    ret = inference_yolov5_model(&rknn_app_ctx_, &src_image, &od_results);
    if (ret != 0) {
        ROS_WARN("Inference failed! ret=%d", ret);
        det_pub_.publish(outputs);
        return;
    }

    // od_results to Detection2DArray
    for (int i = 0; i < od_results.count; i++) {
        const object_detect_result& det = od_results.results[i];

        vision_msgs::Detection2D detection;
        detection.header = outputs.header;  // 继承头部信息

        // 设置类别和置信度（ObjectHypothesisWithPose）
        vision_msgs::ObjectHypothesisWithPose hypothesis;
        hypothesis.id = det.cls_id;        // 类别ID
        hypothesis.score = det.prop;       // 置信度
        detection.results.push_back(hypothesis);

        // 2.3 设置边界框（BoundingBox2D）
        vision_msgs::BoundingBox2D bbox;

        // 计算边界框中心（从左上角坐标转换）
        bbox.center.x = (det.box.left + det.box.right) / 2.0;   // 中心x（像素）
        bbox.center.y = (det.box.top + det.box.bottom) / 2.0;  // 中心y（像素）
        bbox.center.theta = 0.0;

        // 边界框尺寸
        bbox.size_x = det.box.right - det.box.left;    // 宽度（像素）
        bbox.size_y = det.box.bottom - det.box.top;   // 高度（像素）
        
        detection.bbox = bbox;
        
        // 2.4 将单个检测结果添加到数组
        outputs.detections.push_back(detection);
    }

    det_pub_.publish(outputs);
}


int main(int argc, char**argv) {
    ros::init(argc, argv, "det_node");
    DetNode detector;
    ros::spin();
    
    return 0;
}
