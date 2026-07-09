#include <memory>
#include "rclcpp/rclcpp.hpp"
#include "tf2_ros/static_transform_broadcaster.h"//静态坐标广播器类
#include "geometry_msgs/msg/transform_stamped.hpp"//提供消息接口
#include "tf2/LinearMath/Quaternion.h"//提供tf2::Quaternion类
#include "tf2_geometry_msgs/tf2_geometry_msgs.hpp"//x消息类型转换函数
#include"tf2/utils.h"//提供tf2::getEylerTPR()函数
#include"tf2_ros/buffer.h"//提供tf2_ros::Buffer类
#include"tf2_ros/transform_listener.h"//提供tf2_ros::TransformListener类
#include <chrono>
using namespace std::chrono_literals;


class TfListener : public rclcpp::Node
{
public:
  TfListener() : Node("tf_listener")//继承rclcpp::Node类，创建一个名为tf_listener的节点
  {
    tf_buffer_ = std::make_shared<tf2_ros::Buffer>(this->get_clock());//创建tf2_ros::Buffer对象
    tf_listener_ = std::make_shared<tf2_ros::TransformListener>(*tf_buffer_);//创建tf2_ros::TransformListener对象
    timer_ = create_wall_timer(5s, std::bind(&TfListener::lookupTransform, this));
    //创建定时器，周期性调用lookupTransform函数
    }

    void lookupTransform()
    {

        try{
            const auto transform =tf_buffer_->lookupTransform("base_link", "target_point", this->get_clock()->now(),
                                                                rclcpp::Duration::from_seconds(1.0));
                                                                //查找base_link和target_point之间的变换关系
            const auto &translation = transform.transform.translation;
            const auto &rotation = transform.transform.rotation;
            double roll, pitch, yaw;
            tf2::getEulerYPR (rotation,yaw, pitch, roll);//将四元数转换为欧拉角
            RCLCPP_INFO(this->get_logger(), "Translation: x=%.2f, y=%.2f, z=%.2f", translation.x, translation.y, translation.z);
            RCLCPP_INFO(this->get_logger(), "Rotation: roll=%.2f, pitch=%.2f, yaw=%.2f", roll, pitch, yaw);
            
        }catch (tf2::TransformException & ex) {
            RCLCPP_WARN(this->get_logger(), "Could not transform: %s", ex.what());
        }
    }

    private:
    std::shared_ptr<tf2_ros::Buffer> tf_buffer_;
    std::shared_ptr<tf2_ros::TransformListener> tf_listener_;
    rclcpp::TimerBase::SharedPtr timer_;
};      

int main(int argc, char * argv[])
{
  rclcpp::init(argc, argv);
  auto node = std::make_shared<TfListener>();
  rclcpp::spin(node);
  rclcpp::shutdown();
  return 0;
}