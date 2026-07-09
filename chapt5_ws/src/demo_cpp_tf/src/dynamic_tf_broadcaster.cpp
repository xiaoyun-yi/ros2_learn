#include <memory>
#include "rclcpp/rclcpp.hpp"
#include "tf2_ros/transform_broadcaster.h"//动态坐标广播器类
#include "geometry_msgs/msg/transform_stamped.hpp"//提供消息接口
#include "tf2/LinearMath/Quaternion.h"//提供tf2::Quaternion类
#include "tf2_geometry_msgs/tf2_geometry_msgs.hpp"//x消息类型转换函数
#include <chrono>
using namespace std::chrono_literals;

class DynamicTfBroadcaster : public rclcpp::Node
{
public:
  DynamicTfBroadcaster() : Node("dynamic_tf_broadcaster")//继承rclcpp::Node类，创建一个名为dynamic_tf_broadcaster的节点
  {
    dynamic_broadcaster_ = std::make_shared<tf2_ros::TransformBroadcaster>(this);
    timer_ = create_wall_timer(100ms, std::bind(&DynamicTfBroadcaster::publishTransform, this));
  }    
  
  void publishTransform()
  {
    geometry_msgs::msg::TransformStamped t;
    t.header.stamp = this->get_clock()->now();
    t.header.frame_id = "base_link";
    t.child_frame_id = "target_point";
    t.transform.translation.x = 2.0;
    t.transform.translation.y = 3.0;
    t.transform.translation.z = 0.0;

    tf2::Quaternion q;  //四元数对象
    q.setRPY(0, 0, 60*M_PI/180.0); // Convert degrees to radians
    t.transform.rotation = tf2::toMsg(q);

    dynamic_broadcaster_->sendTransform(t);
  }

  private:
  std::shared_ptr<tf2_ros::TransformBroadcaster> dynamic_broadcaster_;
  rclcpp::TimerBase::SharedPtr timer_;
};

int main(int argc, char * argv[])
{
  rclcpp::init(argc, argv);
  auto node = std::make_shared<DynamicTfBroadcaster>();
  rclcpp::spin(node);
  rclcpp::shutdown();
  return 0;
}


