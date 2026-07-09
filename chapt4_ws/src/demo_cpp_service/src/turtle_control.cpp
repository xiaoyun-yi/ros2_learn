#include <iostream>
#include <cmath>
#include <rclcpp/rclcpp.hpp>
#include <geometry_msgs/msg/twist.hpp>
#include <turtlesim/msg/pose.hpp>
#include <chrono>
using namespace std::chrono_literals;
#include "chapt4_interfaces/srv/patrol.hpp"
using Patrol = chapt4_interfaces::srv::Patrol;

#include"rcl_interfaces/msg/set_parameters_result.hpp"
using SetParametersResult = rcl_interfaces::msg::SetParametersResult;

class TurtleControlNode : public rclcpp::Node
{
    private:
        rclcpp::Service<Patrol>::SharedPtr patrol_service_;    
        rclcpp::Publisher<geometry_msgs::msg::Twist>::SharedPtr publisher_;
        rclcpp::Subscription<turtlesim::msg::Pose>  ::SharedPtr subscriber_;
        rclcpp::TimerBase::SharedPtr timer_;//定时器
        double target_x_{1.0};//定义目标x
        double target_y_{1.0};//定义目标y
        double k_{1.0};//定义比例增益
        double max_speed_{3.0};//定义最大线速度
        double current_x_{5.5};//当前x坐标
        double current_y_{5.5};//当前y坐标
        double current_theta_{0.0};//当前角度
        OnSetParametersCallbackHandle::SharedPtr parameters_callback_handle_;

    public:
        TurtleControlNode(const std::string & node_name): Node(node_name)
        {
            this->declare_parameter("k", 1.0);
            this->declare_parameter("max_speed", 1.0);
            this->get_parameter("k", k_);
            this->get_parameter("max_speed", max_speed_);
            parameters_callback_handle_ = this->add_on_set_parameters_callback(
                [&](const std::vector<rclcpp::Parameter> & parameters)
                ->SetParametersResult
                {
                    for(auto param : parameters)
                    {
                        if(param.get_name() == "k")
                        {
                            k_ = param.as_double();
                            RCLCPP_INFO(this->get_logger(), "更新参数 k 为 %.2f", k_);
                        }
                        else if(param.get_name() == "max_speed")
                        {
                            max_speed_ = param.as_double();
                            RCLCPP_INFO(this->get_logger(), "更新参数 max_speed 为 %.2f", max_speed_);
                        }
                    }
                    auto result = SetParametersResult();
                    result.successful = true;
                    return result;
                });
            patrol_service_=this->create_service<Patrol>(
                "patrol", [&](const std::shared_ptr<Patrol::Request> request, std::shared_ptr<Patrol::Response> response)
               ->void{
                if ((0<request->target_x && request->target_x<12.0f) && (0<request->target_y && request->target_y<12.0f))
                {                //上面这个是lambda函数
                    target_x_=request->target_x;
                    target_y_=request->target_y;
                    response->result=Patrol::Response::SUCCESS;
                    RCLCPP_INFO(this->get_logger(), "设置目标点为：x=%.2f, y=%.2f", target_x_, target_y_);
                }
                else
                {
                    response->result=Patrol::Response::FAIL;
                    RCLCPP_WARN(this->get_logger(), "目标点超出范围，请输入0~11之间的值");
                }

            });

            // 创建速度指令发布者
            publisher_ = this->create_publisher<geometry_msgs::msg::Twist>("/turtle1/cmd_vel", 10);
            // 订阅当前位置
            subscriber_ = this->create_subscription<turtlesim::msg::Pose>(
                "/turtle1/pose", 10, [&](const turtlesim::msg::Pose::SharedPtr msg) {
                    current_x_ = msg->x;
                    current_y_ = msg->y;
                    current_theta_ = msg->theta;
                });
            // 定时器：每100ms计算并发送速度指令
            timer_ = this->create_wall_timer(100ms, [&]() {
                double dx = target_x_ - current_x_;
                double dy = target_y_ - current_y_;
                double distance = std::sqrt(dx * dx + dy * dy);
                double angle_to_target = std::atan2(dy, dx);
                double angle_diff = angle_to_target - current_theta_;
                // 角度归一化到 [-pi, pi]
                while (angle_diff > M_PI) angle_diff -= 2 * M_PI;
                while (angle_diff < -M_PI) angle_diff += 2 * M_PI;

                auto twist = geometry_msgs::msg::Twist();
                if (distance < 0.1) {
                    // 到达目标，停止
                    twist.linear.x = 0.0;
                    twist.angular.z = 0.0;
                } else {
                    twist.linear.x = std::min(k_ * distance, max_speed_);
                    twist.angular.z = k_ * 4.0 * angle_diff;
                }
                RCLCPP_INFO_THROTTLE(this->get_logger(), *this->get_clock(), 2000,
                    "目标(%.1f,%.1f) 当前(%.1f,%.1f) v=%.2f w=%.2f",
                    target_x_, target_y_, current_x_, current_y_,
                    twist.linear.x, twist.angular.z);
                publisher_->publish(twist);
            });


               
           
        }
};
    
int main(int argc, char * argv[])
{
    rclcpp::init(argc, argv);
    auto node = std::make_shared<TurtleControlNode>("turtle_control_node");
    rclcpp::spin(node);
    rclcpp::shutdown();
    return 0;
}